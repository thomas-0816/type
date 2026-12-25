# Type Attribute Extension: native runtime type validation for PHP 8.2+ using attributes

This C extension adds runtime type validation to PHP for lists using attribute
classes with native performance:

- `Type('string[]')` attribute, valid on properties
- `Param(foo: 'string[]')` attribute, valid on parameters, functions, and methods
- `Returns('string[]')` attribute, valid on functions and methods
- `T[]`, a true PHP list (sequential integer keys `0..n-1` in order), not an
  associative array
- Examples: `int[]`, `string[]`, `int[] | string[]`, `float[]`, `SomeClass[]`

Type expressions are strings parsed into cached ASTs. PHP does not support
list types natively: `array` accepts any shape, while `T[]` validates both the
list structure and every element type.
Values are validated, when properties are written, when functions or methods are called (arguments),
when functions or methods return.

## Basic usage

```php
<?php

class Test {
    #[Type('int[] | string[]')]
    public array $foo = [];

    #[Type('float[]')]
    public array $baz = [];

    #[Param(foo: 'int[] | string[]')]
    #[Param(baz: 'float[]')]
    #[Returns('string[] | Test[]')]
    public function testArray(array $foo, string $bar, array $baz): array {
        return $foo;
    }
}

$t = new Test;
$t->foo = [1, 2];          // ok
$t->foo = ['a', 'b'];      // ok
$t->foo = [1, 'a'];        // TypeError (not int[] and not string[])

// Parameter-level attributes also work:
function f(#[Param('int[] | string[]')] $x): void {}

// Function-level attributes with named or positional arguments:
#[Param(foo: 'int[] | string[]')]
#[Param(baz: 'float[]')]
#[Returns('string[] | Test[]')]
function testArray(array $foo, array $baz): array {
    return [];
}
```

In namespaces, use `use Type;` / `use Param;` / `use Returns;`, or reference the attribute fully qualified as `#[\Type(...)]`.

## Compatibility

- PHP: PHP 8.2+ (NTS and ZTS)
- OS: Linux, macOS 15+, Windows 2022+
- CPU baseline: Intel/AMD with AVX2, Apple M1 or newer

## Install with PIE

```sh
# load automatically
pie install thomas-0816/type

# load on demand
pie install --skip-enable-extension thomas-0816/type
php -d extension=type some_script.php
```

## Type expression syntax

- Primitives/aliases: `int`, `integer`, `float`, `double`, `string`, `bool`,
  `boolean`, `array`, `non-empty-array`,
  `array-key-int` (array with integer-only keys),
  `array-key-string` (array with string-only keys), `object`,
  `callable`, `iterable`, `mixed`, `null`, `true`, `false`, `void`, `never`,
  `resource`, `scalar`, `numeric`, `positive-int`,
  `negative-int`, `positive-float`, `negative-float`, `finite-float` (float
  excluding `INF`, `-INF`, and `NAN`), `non-empty-string`,
  `class-string` (string naming an existing class, interface, trait,
  or enum)
- Classes/interfaces: `Foo`, `\App\Foo`, `self`, `static`, `parent`
- Lists: `T[]`; nested lists: `T[][]`, etc. Every `T[]` requires a PHP list
  (sequential integer keys `0..n-1` in order), not an associative array.
  Use the plain `array` type when any array shape is acceptable.
- Unions: `A | B`
- Intersections: `A & B`
- Nullable shorthand: `?T` (equivalent to `T | null`)
- String literals: `"asc"`, `"desc"` (exact case-sensitive match), usable in
  unions such as `"asc" | "desc"`; single quotes are also accepted.
- Parentheses and whitespace are supported.

Validation is strict for scalar element types: `int` accepts only PHP ints,
`float`/`double` accepts PHP floats and integers (integers pass through
unchanged, including under `strict_types=1`), `string` only strings, and
`bool` only true/false. `float[]` likewise accepts integer elements without
converting them.

Class names in expressions are resolved relative to the declaring class
namespace first, then globally. PHP `use` import aliases cannot be seen from
an opaque string; use a leading `\` or `SomeClass::class . '[]'` for fully
qualified names. A missing class simply does not match.

## Property validation coverage

Validated property writes include:

- `$obj->prop = $value`
- `$obj->prop =& $value`
- `$obj->prop[] = $value`
- `$obj->prop[$key][] = $value`
- `$obj->prop += ...`
- `$obj->prop .= ...`
- `$obj->prop[$key] += ...`
- `$obj->prop[$key]++`, etc.
- Dynamic property names and private/protected properties

When an array element is invalid, the `TypeError` reports the failing path,
for example:

```
Cannot assign float to property Test::$foo of type int[] | string[] (at [1])
```

### References are rejected

References are never considered valid values of a typed property, parameter,
or return value. This prevents a later mutation through an alias from
bypassing validation:

```php
$ref = 42;
$test->foo = [1, 1, 2, 1, &$ref];
// TypeError: Cannot assign reference to property Test::$foo of type int[] | string[] (at [4])
```

The following attempts to create a reference to a typed property are also
rejected with a `TypeError`:

- Aliasing a property or its element (`$ref =& $test->foo`, `$ref =& $test->foo[0]`)
- Assigning a property by reference (`$test->foo =& $ref`, `$test->foo[] =& $ref`)
- Storing a property or element reference in an array literal (`$arr = [&$test->foo]`)
- Passing a property or element by reference via an array
  (`call_user_func_array(..., [&$test->foo])`)
- Iterating by reference (`foreach ($test->foo as &$v)`)
- Returning a typed property or by-reference typed values

### By-reference function arguments

Direct by-reference calls on typed properties are supported, including
`sort($test->foo)`, user functions and methods with `&$param` parameters, and
dynamic calls:

```php
$test->foo = [3, 1, 2];
sort($test->foo);              // ok, $test->foo is now [1, 2, 3]
```

The argument is passed as a detached copy. When the call returns, the updated
value is validated and written back to the property. If the function changes
it to an invalid value, a `TypeError` is thrown and the property keeps its
original value. A reference that escapes the call (for example by storing it
in a global) only aliases the detached copy and can never bypass property
validation.

Calling a function that takes a by-reference argument through
`call_user_func_array(..., [&$test->foo])` still rejects creating the reference
in the array.

### Known limitations / bypasses

Like any runtime attribute layer built on PHP opcodes, the following paths
cannot be fully intercepted and are not validated:

- Writes performed internally by Reflection or by C extensions
- Static properties (instance property opcodes are intercepted)
- The initial default value of a property at object construction time
- Indirect array writes on hooked/virtual properties are skipped rather than
  risking incorrect backing-slot access (direct assignments are validated)

## Caching

At request start the extension initializes two hash maps:

1. `type_cache`: raw type-expression string -> parsed `php_type_compiled` AST,
   with a custom destructor that frees the AST.
2. `prop_cache`: `zend_property_info*` -> cached compiled property rule, so a
   property write does not re-evaluate its attribute on every write.

All caches are destroyed at request shutdown. Function/method argument and
return validation reuses the parsed AST cache on every call.

For inspection, a small debug helper is available:

```php
var_dump(type_cache_stats());
// [
//   "hits" => ...,
//   "misses" => ...,
//   "type_entries" => ...,
//   "property_cache_hits" => ...,
//   "property_cache_misses" => ...,
//   "property_entries" => ...,
//   "pending_property_paths" => ...,
// ]
```

`pending_property_paths` tracks temporary write-chain paths for indirect
`$obj->prop[...]` writes and should normally be `0` after a statement.

`type_cache_clear()` empties the parsed type cache and the dependent property
rule cache.

## Build

```sh
phpize
./configure --enable-type
make
NO_INTERACTION=1 TEST_PHP_ARGS="--show-diff --show-clean -q" make test
php -d extension=modules/type.so example.php
```

## AI Disclosure

The code is written by AI, manually and automatically tested.

## License

MIT License
