# type — runtime type validation attributes for PHP 8.6

This extension provides two internal PHP attribute classes:

- `#[Type(...)]` on properties, parameters, functions, and methods
- `#[TypeReturn(...)]` on functions and methods

Type expressions are strings and are parsed into cached ASTs. Values are
validated when properties are written, when functions/methods are called
(arguments), and when they return.

## Build

```sh
phpize
./configure --enable-type
make -j4
php -d extension=modules/type.so example.php
```

The extension was built and tested with PHP 8.6.1 NTS on Linux.

## Basic usage

```php
<?php

class Test {
    #[Type('int[] | string[]')]
    public array $foo = [];

    #[Type('float[]')]
    public array $baz = [];

    #[Type(foo: 'int[] | string[]', baz: 'float[]')]
    #[TypeReturn('string[] | Test[]')]
    public function testArray(array $foo, array $baz): array {
        return $foo;
    }
}

$t = new Test;
$t->foo = [1, 2];          // ok
$t->foo = ['a', 'b'];      // ok
$t->foo = [1, 'a'];        // TypeError (not int[] and not string[])

// Parameter-level attributes also work:
function f(#[Type('int[] | string[]')] $x): void {}

// Function-level attributes with named or positional arguments:
#[Type(foo: 'int[] | string[]', baz: 'float[]')]
#[TypeReturn('string[] | Test[]')]
function testArray(array $foo, array $baz): array {
    return [];
}
```

In a namespace, use `use Type;` / `use TypeReturn;` or `#[\Type(...)]`.

## Type expression syntax

- Primitives/aliases: `int`, `integer`, `float`, `double`, `string`, `bool`,
  `boolean`, `array`, `object`, `callable`, `iterable`, `mixed`, `null`,
  `true`, `false`, `void`, `never`, `resource`, `scalar`, `numeric`
- Classes/interfaces: `Foo`, `\App\Foo`, `self`, `static`, `parent`
- Lists: `T[]`; nested lists: `T[][]`, etc. Every `T[]` requires a PHP list
  (sequential integer keys `0..n-1` in order), not an associative array.
  Use the plain `array` type when any array shape is acceptable.
- Unions: `A | B`
- Intersections: `A & B`
- Nullable shorthand: `?T` (equivalent to `T | null`)
- Parentheses and whitespace are supported.

Validation is strict for scalar element types: `int` accepts only PHP ints,
`float`/`double` accepts only PHP floats (not ints), `string` only strings,
and `bool` only true/false.

Class names in expressions are resolved relative to the declaring class
namespace first, then globally. PHP `use` import aliases cannot be seen from
an opaque string; use a leading `\` or `SomeClass::class . '[]'` for fully
qualified names. A missing class simply does not match.

## Property validation coverage

Validated property writes include:

- `$obj->prop = $value`
- `$obj->prop =& $value`
- `$obj->prop[] = $value`, `$obj->prop[$key][] = $value`
- `$obj->prop += ...`, `$obj->prop .= ...`, and other compound assignments
- `$obj->prop[$key] += ...`, `$obj->prop[$key]++`, etc.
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

The following attempts to create or pass a reference to a typed property are
also rejected with a `TypeError`:

- Aliasing a property or its element (`$ref =& $test->foo`, `$ref =& $test->foo[0]`)
- Assigning a property by reference (`$test->foo =& $ref`, `$test->foo[] =& $ref`)
- Storing a property or element reference in an array literal (`$arr = [&$test->foo]`)
- Passing a property or element by reference to a function (`sort($test->foo)`,
  dynamic by-reference calls, `call_user_func_array(..., [&$test->foo])`)
- Iterating by reference (`foreach ($test->foo as &$v)`)
- Returning a typed property or by-reference typed values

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
