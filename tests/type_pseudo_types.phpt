--TEST--
Type: pseudo-types refined ints, floats, strings, class-string, array types, double, numeric, scalar
--EXTENSIONS--
type
--FILE--
<?php

class PseudoTestClass {}
interface PseudoTestInterface {}
trait PseudoTestTrait {}
enum PseudoTestEnum {}

class PositiveIntProp        { #[Type('positive-int')]                    public $v; }
class NegativeIntProp        { #[Type('negative-int')]                    public $v; }
class PositiveFloatProp      { #[Type('positive-float')]                  public $v; }
class NegativeFloatProp      { #[Type('negative-float')]                  public $v; }
class FiniteFloatProp        { #[Type('finite-float')]                    public $v; }
class NonEmptyStringProp     { #[Type('non-empty-string')]                 public $v; }
class ClassStringProp        { #[Type('class-string')]                     public $v; }
class RemovedAssocArrayProp  { #[Type('associative-array')]                public $v; }
class ArrayKeyIntProp{ #[Type('array-key-int')]            public $v; }
class ArrayKeyStringProp{ #[Type('array-key-string')]         public $v; }
class NonEmptyArrayProp      { #[Type('non-empty-array')]                  public $v; }
class DoubleProp             { #[Type('double')]                           public $v; }
class NumericProp            { #[Type('numeric')]                          public $v; }
class ScalarProp             { #[Type('scalar')]                           public $v; }
class PositiveIntListProp    { #[Type('positive-int[]')]                   public $v; }
class NonEmptyStringListProp { #[Type('non-empty-string[]')]               public $v; }
class RefinedUnionProp       { #[Type('positive-int | non-empty-string')]  public $v; }

function expect_valid(object $obj, string $label, mixed $value): void
{
    try {
        $obj->v = $value;
        echo "valid ok: $label\n";
    } catch (Throwable $e) {
        echo "UNEXPECTED ", get_class($e), ": $label (", $e->getMessage(), ")\n";
    }
}

function expect_invalid(object $obj, string $label, mixed $value): void
{
    try {
        $obj->v = $value;
        echo "UNEXPECTED ACCEPT: $label\n";
    } catch (TypeError $e) {
        echo "invalid ok: $label\n";
    } catch (Throwable $e) {
        echo "WRONG EXCEPTION ", get_class($e), ": $label (", $e->getMessage(), ")\n";
    }
}

$positiveInt = new PositiveIntProp;
expect_valid($positiveInt, 'positive-int accepts 1', 1);
expect_valid($positiveInt, 'positive-int accepts 42', 42);
expect_valid($positiveInt, 'positive-int accepts PHP_INT_MAX', PHP_INT_MAX);
expect_invalid($positiveInt, 'positive-int rejects 0', 0);
expect_invalid($positiveInt, 'positive-int rejects -1', -1);
expect_invalid($positiveInt, 'positive-int rejects PHP_INT_MIN', PHP_INT_MIN);
expect_invalid($positiveInt, 'positive-int rejects float', 1.0);
expect_invalid($positiveInt, 'positive-int rejects string', '1');
expect_invalid($positiveInt, 'positive-int rejects true', true);
expect_invalid($positiveInt, 'positive-int rejects false', false);
expect_invalid($positiveInt, 'positive-int rejects null', null);
expect_invalid($positiveInt, 'positive-int rejects array', []);
expect_invalid($positiveInt, 'positive-int rejects object', new stdClass);

$negativeInt = new NegativeIntProp;
expect_valid($negativeInt, 'negative-int accepts -1', -1);
expect_valid($negativeInt, 'negative-int accepts -42', -42);
expect_valid($negativeInt, 'negative-int accepts PHP_INT_MIN', PHP_INT_MIN);
expect_invalid($negativeInt, 'negative-int rejects 0', 0);
expect_invalid($negativeInt, 'negative-int rejects 1', 1);
expect_invalid($negativeInt, 'negative-int rejects PHP_INT_MAX', PHP_INT_MAX);
expect_invalid($negativeInt, 'negative-int rejects float', -1.0);
expect_invalid($negativeInt, 'negative-int rejects string', '-1');
expect_invalid($negativeInt, 'negative-int rejects true', true);
expect_invalid($negativeInt, 'negative-int rejects false', false);
expect_invalid($negativeInt, 'negative-int rejects null', null);
expect_invalid($negativeInt, 'negative-int rejects array', []);
expect_invalid($negativeInt, 'negative-int rejects object', new stdClass);

$positiveFloat = new PositiveFloatProp;
expect_valid($positiveFloat, 'positive-float accepts 1.5', 1.5);
expect_valid($positiveFloat, 'positive-float accepts 0.5', 0.5);
expect_valid($positiveFloat, 'positive-float accepts PHP_FLOAT_MAX', PHP_FLOAT_MAX);
expect_valid($positiveFloat, 'positive-float accepts INF', INF);
expect_invalid($positiveFloat, 'positive-float rejects 0.0', 0.0);
expect_invalid($positiveFloat, 'positive-float rejects -0.5', -0.5);
expect_invalid($positiveFloat, 'positive-float rejects -INF', -INF);
expect_invalid($positiveFloat, 'positive-float rejects NAN', NAN);
expect_valid($positiveFloat, 'positive-float accepts int', 1);
expect_invalid($positiveFloat, 'positive-float rejects zero int', 0);
expect_invalid($positiveFloat, 'positive-float rejects negative int', -1);
expect_invalid($positiveFloat, 'positive-float rejects numeric string', '1.5');
expect_invalid($positiveFloat, 'positive-float rejects true', true);
expect_invalid($positiveFloat, 'positive-float rejects false', false);
expect_invalid($positiveFloat, 'positive-float rejects null', null);
expect_invalid($positiveFloat, 'positive-float rejects array', []);
expect_invalid($positiveFloat, 'positive-float rejects object', new stdClass);

$negativeFloat = new NegativeFloatProp;
expect_valid($negativeFloat, 'negative-float accepts -1.5', -1.5);
expect_valid($negativeFloat, 'negative-float accepts -0.5', -0.5);
expect_valid($negativeFloat, 'negative-float accepts -PHP_FLOAT_MAX', -PHP_FLOAT_MAX);
expect_valid($negativeFloat, 'negative-float accepts -INF', -INF);
expect_invalid($negativeFloat, 'negative-float rejects 0.0', 0.0);
expect_invalid($negativeFloat, 'negative-float rejects 0.5', 0.5);
expect_invalid($negativeFloat, 'negative-float rejects INF', INF);
expect_invalid($negativeFloat, 'negative-float rejects NAN', NAN);
expect_valid($negativeFloat, 'negative-float accepts int', -1);
expect_invalid($negativeFloat, 'negative-float rejects zero int', 0);
expect_invalid($negativeFloat, 'negative-float rejects positive int', 1);
expect_invalid($negativeFloat, 'negative-float rejects numeric string', '-1.5');
expect_invalid($negativeFloat, 'negative-float rejects true', true);
expect_invalid($negativeFloat, 'negative-float rejects false', false);
expect_invalid($negativeFloat, 'negative-float rejects null', null);
expect_invalid($negativeFloat, 'negative-float rejects array', []);
expect_invalid($negativeFloat, 'negative-float rejects object', new stdClass);

$finiteFloat = new FiniteFloatProp;
expect_valid($finiteFloat, 'finite-float accepts 0.0', 0.0);
expect_valid($finiteFloat, 'finite-float accepts 1.5', 1.5);
expect_valid($finiteFloat, 'finite-float accepts -1.5', -1.5);
expect_valid($finiteFloat, 'finite-float accepts PHP_FLOAT_MAX', PHP_FLOAT_MAX);
expect_valid($finiteFloat, 'finite-float accepts -PHP_FLOAT_MAX', -PHP_FLOAT_MAX);
expect_invalid($finiteFloat, 'finite-float rejects INF', INF);
expect_invalid($finiteFloat, 'finite-float rejects -INF', -INF);
expect_invalid($finiteFloat, 'finite-float rejects NAN', NAN);
expect_valid($finiteFloat, 'finite-float accepts int', 1);
expect_valid($finiteFloat, 'finite-float accepts zero int', 0);
expect_valid($finiteFloat, 'finite-float accepts negative int', -1);
expect_invalid($finiteFloat, 'finite-float rejects numeric string', '1.5');
expect_invalid($finiteFloat, 'finite-float rejects true', true);
expect_invalid($finiteFloat, 'finite-float rejects false', false);
expect_invalid($finiteFloat, 'finite-float rejects null', null);
expect_invalid($finiteFloat, 'finite-float rejects array', []);
expect_invalid($finiteFloat, 'finite-float rejects object', new stdClass);

$nonEmpty = new NonEmptyStringProp;
expect_valid($nonEmpty, 'non-empty-string accepts letter', 'a');
expect_valid($nonEmpty, 'non-empty-string accepts zero string', '0');
expect_valid($nonEmpty, 'non-empty-string accepts space', ' ');
expect_valid($nonEmpty, 'non-empty-string accepts word', 'hello');
expect_invalid($nonEmpty, 'non-empty-string rejects empty string', '');
expect_invalid($nonEmpty, 'non-empty-string rejects int zero', 0);
expect_invalid($nonEmpty, 'non-empty-string rejects int one', 1);
expect_invalid($nonEmpty, 'non-empty-string rejects false', false);
expect_invalid($nonEmpty, 'non-empty-string rejects true', true);
expect_invalid($nonEmpty, 'non-empty-string rejects null', null);
expect_invalid($nonEmpty, 'non-empty-string rejects array', []);
expect_invalid($nonEmpty, 'non-empty-string rejects object', new stdClass);

$classString = new ClassStringProp;
expect_valid($classString, 'class-string accepts stdClass', stdClass::class);
expect_valid($classString, 'class-string accepts user class', PseudoTestClass::class);
expect_valid($classString, 'class-string accepts interface', PseudoTestInterface::class);
expect_valid($classString, 'class-string accepts trait', PseudoTestTrait::class);
expect_valid($classString, 'class-string accepts enum', PseudoTestEnum::class);
expect_valid($classString, 'class-string accepts Traversable interface', Traversable::class);
expect_valid($classString, 'class-string accepts uppercase class name', 'STDCLASS');
expect_valid($classString, 'class-string accepts leading backslash', '\\stdClass');
expect_invalid($classString, 'class-string rejects missing class', 'NoSuchClassPseudo');
expect_invalid($classString, 'class-string rejects empty string', '');
expect_invalid($classString, 'class-string rejects trailing space', 'stdClass ');
expect_invalid($classString, 'class-string rejects int', 123);
expect_invalid($classString, 'class-string rejects object', new stdClass);
expect_invalid($classString, 'class-string rejects array', []);
expect_invalid($classString, 'class-string rejects null', null);
expect_invalid($classString, 'class-string rejects false', false);

$removedAssoc = new RemovedAssocArrayProp;
expect_invalid($removedAssoc, 'associative-array removed rejects associative array', ['a' => 1]);
expect_invalid($removedAssoc, 'associative-array removed rejects list', [1, 2]);
expect_invalid($removedAssoc, 'associative-array removed rejects empty array', []);

$assocInt = new ArrayKeyIntProp;
expect_valid($assocInt, 'array-key-int accepts single gap key', [1 => 'a']);
expect_valid($assocInt, 'array-key-int accepts keys starting at 1', [1 => 'a', 2 => 'b']);
expect_valid($assocInt, 'array-key-int accepts gap key', [0 => 'a', 2 => 'b']);
expect_valid($assocInt, 'array-key-int accepts reordered keys', [1 => 'b', 0 => 'a']);
expect_valid($assocInt, 'array-key-int accepts negative key', [-1 => 'a']);
expect_valid($assocInt, 'array-key-int accepts nested values', [1 => [1, 2], 3 => ['a' => 1]]);
expect_invalid($assocInt, 'array-key-int rejects empty array', []);
expect_invalid($assocInt, 'array-key-int rejects packed list', [1, 2, 3]);
expect_invalid($assocInt, 'array-key-int rejects explicit packed list', [0 => 'a', 1 => 'b']);
expect_invalid($assocInt, 'array-key-int rejects string key', ['a' => 1]);
expect_invalid($assocInt, 'array-key-int rejects mixed keys', [0 => 'a', 'b' => 2]);
expect_invalid($assocInt, 'array-key-int rejects gap key plus string key', [1 => 'a', 'b' => 2]);
expect_invalid($assocInt, 'array-key-int rejects string', 'a');
expect_invalid($assocInt, 'array-key-int rejects int', 1);
expect_invalid($assocInt, 'array-key-int rejects true', true);
expect_invalid($assocInt, 'array-key-int rejects null', null);
expect_invalid($assocInt, 'array-key-int rejects object', new stdClass);

$assocString = new ArrayKeyStringProp;
expect_valid($assocString, 'array-key-string accepts string key', ['a' => 1]);
expect_valid($assocString, 'array-key-string accepts multiple string keys', ['a' => 1, 'b' => 2]);
expect_valid($assocString, 'array-key-string accepts special string key', ['key with spaces' => 1]);
expect_valid($assocString, 'array-key-string accepts nested values', ['a' => [1, 2], 'b' => ['x' => 1]]);
expect_valid($assocString, 'array-key-string accepts empty array', []);
expect_invalid($assocString, 'array-key-string rejects packed list', [1, 2, 3]);
expect_invalid($assocString, 'array-key-string rejects explicit packed list', [0 => 'a', 1 => 'b']);
expect_invalid($assocString, 'array-key-string rejects integer key', [1 => 'a']);
expect_invalid($assocString, 'array-key-string rejects mixed keys', [0 => 'a', 'b' => 2]);
expect_invalid($assocString, 'array-key-string rejects string and integer keys', ['a' => 1, 2 => 'b']);
expect_invalid($assocString, 'array-key-string rejects numeric string key cast to int', ['0' => 'a']);
expect_invalid($assocString, 'array-key-string rejects string', 'a');
expect_invalid($assocString, 'array-key-string rejects int', 1);
expect_invalid($assocString, 'array-key-string rejects float', 1.5);
expect_invalid($assocString, 'array-key-string rejects true', true);
expect_invalid($assocString, 'array-key-string rejects false', false);
expect_invalid($assocString, 'array-key-string rejects null', null);
expect_invalid($assocString, 'array-key-string rejects object', new stdClass);

$nonEmptyArray = new NonEmptyArrayProp;
expect_valid($nonEmptyArray, 'non-empty-array accepts single element list', [1]);
expect_valid($nonEmptyArray, 'non-empty-array accepts list', [1, 2, 3]);
expect_valid($nonEmptyArray, 'non-empty-array accepts associative array', ['a' => 1]);
expect_valid($nonEmptyArray, 'non-empty-array accepts mixed-key array', [0 => 'a', 'b' => 2]);
expect_valid($nonEmptyArray, 'non-empty-array accepts numeric associative array', [1 => 'a']);
expect_valid($nonEmptyArray, 'non-empty-array accepts nested arrays', [[]]);
expect_invalid($nonEmptyArray, 'non-empty-array rejects empty array', []);
expect_invalid($nonEmptyArray, 'non-empty-array rejects string', 'a');
expect_invalid($nonEmptyArray, 'non-empty-array rejects int', 1);
expect_invalid($nonEmptyArray, 'non-empty-array rejects float', 1.5);
expect_invalid($nonEmptyArray, 'non-empty-array rejects true', true);
expect_invalid($nonEmptyArray, 'non-empty-array rejects false', false);
expect_invalid($nonEmptyArray, 'non-empty-array rejects null', null);
expect_invalid($nonEmptyArray, 'non-empty-array rejects object', new stdClass);
$resource = fopen('php://memory', 'r+');
expect_invalid($nonEmptyArray, 'non-empty-array rejects resource', $resource);
fclose($resource);

$double = new DoubleProp;
expect_valid($double, 'double accepts float', 1.5);
expect_valid($double, 'double accepts negative float', -0.5);
expect_valid($double, 'double accepts zero float', 0.0);
expect_valid($double, 'double accepts INF', INF);
expect_valid($double, 'double accepts NAN', NAN);
expect_valid($double, 'double accepts int', 1);
expect_valid($double, 'double accepts zero int', 0);
expect_invalid($double, 'double rejects numeric string', '1.5');
expect_invalid($double, 'double rejects true', true);
expect_invalid($double, 'double rejects null', null);
expect_invalid($double, 'double rejects array', []);
expect_invalid($double, 'double rejects object', new stdClass);

$numeric = new NumericProp;
expect_valid($numeric, 'numeric accepts int', 1);
expect_valid($numeric, 'numeric accepts zero', 0);
expect_valid($numeric, 'numeric accepts negative int', -5);
expect_valid($numeric, 'numeric accepts float', 1.5);
expect_valid($numeric, 'numeric accepts negative float', -0.5);
expect_valid($numeric, 'numeric accepts integer string', '123');
expect_valid($numeric, 'numeric accepts negative integer string', '-45');
expect_valid($numeric, 'numeric accepts float string', '1.5');
expect_valid($numeric, 'numeric accepts exponent string', '1e3');
expect_invalid($numeric, 'numeric rejects non-numeric string', 'abc');
expect_invalid($numeric, 'numeric rejects empty string', '');
expect_invalid($numeric, 'numeric rejects trailing garbage', '12abc');
expect_invalid($numeric, 'numeric rejects true', true);
expect_invalid($numeric, 'numeric rejects false', false);
expect_invalid($numeric, 'numeric rejects null', null);
expect_invalid($numeric, 'numeric rejects array', []);
expect_invalid($numeric, 'numeric rejects object', new stdClass);

$scalar = new ScalarProp;
expect_valid($scalar, 'scalar accepts int', 1);
expect_valid($scalar, 'scalar accepts zero', 0);
expect_valid($scalar, 'scalar accepts float', 1.5);
expect_valid($scalar, 'scalar accepts string', 'x');
expect_valid($scalar, 'scalar accepts empty string', '');
expect_valid($scalar, 'scalar accepts true', true);
expect_valid($scalar, 'scalar accepts false', false);
expect_invalid($scalar, 'scalar rejects null', null);
expect_invalid($scalar, 'scalar rejects array', []);
expect_invalid($scalar, 'scalar rejects object', new stdClass);
$resource = fopen('php://memory', 'r+');
expect_invalid($scalar, 'scalar rejects resource', $resource);
fclose($resource);

$positiveList = new PositiveIntListProp;
expect_valid($positiveList, 'positive-int[] accepts empty list', []);
expect_valid($positiveList, 'positive-int[] accepts positive list', [1, 2, PHP_INT_MAX]);
expect_invalid($positiveList, 'positive-int[] rejects zero element', [1, 0]);
expect_invalid($positiveList, 'positive-int[] rejects negative element', [1, -1]);
expect_invalid($positiveList, 'positive-int[] rejects float element', [1, 2.0]);
expect_invalid($positiveList, 'positive-int[] rejects string element', [1, '2']);
expect_invalid($positiveList, 'positive-int[] rejects associative array', ['a' => 1]);
expect_invalid($positiveList, 'positive-int[] rejects scalar', 1);

$nonEmptyList = new NonEmptyStringListProp;
expect_valid($nonEmptyList, 'non-empty-string[] accepts non-empty strings', ['a', 'b']);
expect_invalid($nonEmptyList, 'non-empty-string[] rejects empty element', ['a', '']);
expect_invalid($nonEmptyList, 'non-empty-string[] rejects int element', ['a', 1]);

$union = new RefinedUnionProp;
expect_valid($union, 'positive-int|non-empty-string accepts positive int', 42);
expect_valid($union, 'positive-int|non-empty-string accepts non-empty string', 'a');
expect_valid($union, 'positive-int|non-empty-string accepts zero string', '0');
expect_invalid($union, 'positive-int|non-empty-string rejects zero', 0);
expect_invalid($union, 'positive-int|non-empty-string rejects negative int', -1);
expect_valid($union, 'positive-int|non-empty-string accepts space string', ' ');
expect_invalid($union, 'positive-int|non-empty-string rejects empty string', '');
expect_invalid($union, 'positive-int|non-empty-string rejects float', 1.5);
expect_invalid($union, 'positive-int|non-empty-string rejects true', true);
expect_invalid($union, 'positive-int|non-empty-string rejects null', null);
expect_invalid($union, 'positive-int|non-empty-string rejects array', []);

?>
--EXPECT--
valid ok: positive-int accepts 1
valid ok: positive-int accepts 42
valid ok: positive-int accepts PHP_INT_MAX
invalid ok: positive-int rejects 0
invalid ok: positive-int rejects -1
invalid ok: positive-int rejects PHP_INT_MIN
invalid ok: positive-int rejects float
invalid ok: positive-int rejects string
invalid ok: positive-int rejects true
invalid ok: positive-int rejects false
invalid ok: positive-int rejects null
invalid ok: positive-int rejects array
invalid ok: positive-int rejects object
valid ok: negative-int accepts -1
valid ok: negative-int accepts -42
valid ok: negative-int accepts PHP_INT_MIN
invalid ok: negative-int rejects 0
invalid ok: negative-int rejects 1
invalid ok: negative-int rejects PHP_INT_MAX
invalid ok: negative-int rejects float
invalid ok: negative-int rejects string
invalid ok: negative-int rejects true
invalid ok: negative-int rejects false
invalid ok: negative-int rejects null
invalid ok: negative-int rejects array
invalid ok: negative-int rejects object
valid ok: positive-float accepts 1.5
valid ok: positive-float accepts 0.5
valid ok: positive-float accepts PHP_FLOAT_MAX
valid ok: positive-float accepts INF
invalid ok: positive-float rejects 0.0
invalid ok: positive-float rejects -0.5
invalid ok: positive-float rejects -INF
invalid ok: positive-float rejects NAN
valid ok: positive-float accepts int
invalid ok: positive-float rejects zero int
invalid ok: positive-float rejects negative int
invalid ok: positive-float rejects numeric string
invalid ok: positive-float rejects true
invalid ok: positive-float rejects false
invalid ok: positive-float rejects null
invalid ok: positive-float rejects array
invalid ok: positive-float rejects object
valid ok: negative-float accepts -1.5
valid ok: negative-float accepts -0.5
valid ok: negative-float accepts -PHP_FLOAT_MAX
valid ok: negative-float accepts -INF
invalid ok: negative-float rejects 0.0
invalid ok: negative-float rejects 0.5
invalid ok: negative-float rejects INF
invalid ok: negative-float rejects NAN
valid ok: negative-float accepts int
invalid ok: negative-float rejects zero int
invalid ok: negative-float rejects positive int
invalid ok: negative-float rejects numeric string
invalid ok: negative-float rejects true
invalid ok: negative-float rejects false
invalid ok: negative-float rejects null
invalid ok: negative-float rejects array
invalid ok: negative-float rejects object
valid ok: finite-float accepts 0.0
valid ok: finite-float accepts 1.5
valid ok: finite-float accepts -1.5
valid ok: finite-float accepts PHP_FLOAT_MAX
valid ok: finite-float accepts -PHP_FLOAT_MAX
invalid ok: finite-float rejects INF
invalid ok: finite-float rejects -INF
invalid ok: finite-float rejects NAN
valid ok: finite-float accepts int
valid ok: finite-float accepts zero int
valid ok: finite-float accepts negative int
invalid ok: finite-float rejects numeric string
invalid ok: finite-float rejects true
invalid ok: finite-float rejects false
invalid ok: finite-float rejects null
invalid ok: finite-float rejects array
invalid ok: finite-float rejects object
valid ok: non-empty-string accepts letter
valid ok: non-empty-string accepts zero string
valid ok: non-empty-string accepts space
valid ok: non-empty-string accepts word
invalid ok: non-empty-string rejects empty string
invalid ok: non-empty-string rejects int zero
invalid ok: non-empty-string rejects int one
invalid ok: non-empty-string rejects false
invalid ok: non-empty-string rejects true
invalid ok: non-empty-string rejects null
invalid ok: non-empty-string rejects array
invalid ok: non-empty-string rejects object
valid ok: class-string accepts stdClass
valid ok: class-string accepts user class
valid ok: class-string accepts interface
valid ok: class-string accepts trait
valid ok: class-string accepts enum
valid ok: class-string accepts Traversable interface
valid ok: class-string accepts uppercase class name
valid ok: class-string accepts leading backslash
invalid ok: class-string rejects missing class
invalid ok: class-string rejects empty string
invalid ok: class-string rejects trailing space
invalid ok: class-string rejects int
invalid ok: class-string rejects object
invalid ok: class-string rejects array
invalid ok: class-string rejects null
invalid ok: class-string rejects false
invalid ok: associative-array removed rejects associative array
invalid ok: associative-array removed rejects list
invalid ok: associative-array removed rejects empty array
valid ok: array-key-int accepts single gap key
valid ok: array-key-int accepts keys starting at 1
valid ok: array-key-int accepts gap key
valid ok: array-key-int accepts reordered keys
valid ok: array-key-int accepts negative key
valid ok: array-key-int accepts nested values
invalid ok: array-key-int rejects empty array
invalid ok: array-key-int rejects packed list
invalid ok: array-key-int rejects explicit packed list
invalid ok: array-key-int rejects string key
invalid ok: array-key-int rejects mixed keys
invalid ok: array-key-int rejects gap key plus string key
invalid ok: array-key-int rejects string
invalid ok: array-key-int rejects int
invalid ok: array-key-int rejects true
invalid ok: array-key-int rejects null
invalid ok: array-key-int rejects object
valid ok: array-key-string accepts string key
valid ok: array-key-string accepts multiple string keys
valid ok: array-key-string accepts special string key
valid ok: array-key-string accepts nested values
valid ok: array-key-string accepts empty array
invalid ok: array-key-string rejects packed list
invalid ok: array-key-string rejects explicit packed list
invalid ok: array-key-string rejects integer key
invalid ok: array-key-string rejects mixed keys
invalid ok: array-key-string rejects string and integer keys
invalid ok: array-key-string rejects numeric string key cast to int
invalid ok: array-key-string rejects string
invalid ok: array-key-string rejects int
invalid ok: array-key-string rejects float
invalid ok: array-key-string rejects true
invalid ok: array-key-string rejects false
invalid ok: array-key-string rejects null
invalid ok: array-key-string rejects object
valid ok: non-empty-array accepts single element list
valid ok: non-empty-array accepts list
valid ok: non-empty-array accepts associative array
valid ok: non-empty-array accepts mixed-key array
valid ok: non-empty-array accepts numeric associative array
valid ok: non-empty-array accepts nested arrays
invalid ok: non-empty-array rejects empty array
invalid ok: non-empty-array rejects string
invalid ok: non-empty-array rejects int
invalid ok: non-empty-array rejects float
invalid ok: non-empty-array rejects true
invalid ok: non-empty-array rejects false
invalid ok: non-empty-array rejects null
invalid ok: non-empty-array rejects object
invalid ok: non-empty-array rejects resource
valid ok: double accepts float
valid ok: double accepts negative float
valid ok: double accepts zero float
valid ok: double accepts INF
valid ok: double accepts NAN
valid ok: double accepts int
valid ok: double accepts zero int
invalid ok: double rejects numeric string
invalid ok: double rejects true
invalid ok: double rejects null
invalid ok: double rejects array
invalid ok: double rejects object
valid ok: numeric accepts int
valid ok: numeric accepts zero
valid ok: numeric accepts negative int
valid ok: numeric accepts float
valid ok: numeric accepts negative float
valid ok: numeric accepts integer string
valid ok: numeric accepts negative integer string
valid ok: numeric accepts float string
valid ok: numeric accepts exponent string
invalid ok: numeric rejects non-numeric string
invalid ok: numeric rejects empty string
invalid ok: numeric rejects trailing garbage
invalid ok: numeric rejects true
invalid ok: numeric rejects false
invalid ok: numeric rejects null
invalid ok: numeric rejects array
invalid ok: numeric rejects object
valid ok: scalar accepts int
valid ok: scalar accepts zero
valid ok: scalar accepts float
valid ok: scalar accepts string
valid ok: scalar accepts empty string
valid ok: scalar accepts true
valid ok: scalar accepts false
invalid ok: scalar rejects null
invalid ok: scalar rejects array
invalid ok: scalar rejects object
invalid ok: scalar rejects resource
valid ok: positive-int[] accepts empty list
valid ok: positive-int[] accepts positive list
invalid ok: positive-int[] rejects zero element
invalid ok: positive-int[] rejects negative element
invalid ok: positive-int[] rejects float element
invalid ok: positive-int[] rejects string element
invalid ok: positive-int[] rejects associative array
invalid ok: positive-int[] rejects scalar
valid ok: non-empty-string[] accepts non-empty strings
invalid ok: non-empty-string[] rejects empty element
invalid ok: non-empty-string[] rejects int element
valid ok: positive-int|non-empty-string accepts positive int
valid ok: positive-int|non-empty-string accepts non-empty string
valid ok: positive-int|non-empty-string accepts zero string
invalid ok: positive-int|non-empty-string rejects zero
invalid ok: positive-int|non-empty-string rejects negative int
valid ok: positive-int|non-empty-string accepts space string
invalid ok: positive-int|non-empty-string rejects empty string
invalid ok: positive-int|non-empty-string rejects float
invalid ok: positive-int|non-empty-string rejects true
invalid ok: positive-int|non-empty-string rejects null
invalid ok: positive-int|non-empty-string rejects array
