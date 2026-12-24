--TEST--
Type: unions
--EXTENSIONS--
type
--FILE--
<?php

interface Alpha {}
interface Beta {}
class AlphaImpl implements Alpha {}
class BetaImpl implements Beta {}
class BothImpl implements Alpha, Beta {}
class OtherClass {}

class UnionIntString   { #[Type('int | string')]                 public $v; }
class UnionFloatBool   { #[Type('float | bool')]                 public $v; }
class UnionTriple      { #[Type('int | float | string')]         public $v; }
class UnionClasses     { #[Type('Alpha | Beta')]                 public $v; }
class UnionLists       { #[Type('int[] | string[]')]             public $v; }
class UnionArrayObject { #[Type('array | object')]               public $v; }
class UnionNullInt     { #[Type('null | int')]                   public $v; }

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

$intString = new UnionIntString;
expect_valid($intString, 'int|string accepts int', 1);
expect_valid($intString, 'int|string accepts zero', 0);
expect_valid($intString, 'int|string accepts negative int', -10);
expect_valid($intString, 'int|string accepts string', 'hello');
expect_valid($intString, 'int|string accepts empty string', '');
expect_valid($intString, 'int|string accepts numeric string', '123');
expect_invalid($intString, 'int|string rejects float', 1.5);
expect_invalid($intString, 'int|string rejects true', true);
expect_invalid($intString, 'int|string rejects false', false);
expect_invalid($intString, 'int|string rejects null', null);
expect_invalid($intString, 'int|string rejects array', []);
expect_invalid($intString, 'int|string rejects object', new stdClass);

$floatBool = new UnionFloatBool;
expect_valid($floatBool, 'float|bool accepts float', 1.5);
expect_valid($floatBool, 'float|bool accepts negative float', -0.5);
expect_valid($floatBool, 'float|bool accepts true', true);
expect_valid($floatBool, 'float|bool accepts false', false);
expect_invalid($floatBool, 'float|bool rejects int', 1);
expect_invalid($floatBool, 'float|bool rejects zero', 0);
expect_invalid($floatBool, 'float|bool rejects string', '1.5');
expect_invalid($floatBool, 'float|bool rejects null', null);
expect_invalid($floatBool, 'float|bool rejects array', []);

$triple = new UnionTriple;
expect_valid($triple, 'int|float|string accepts int', 1);
expect_valid($triple, 'int|float|string accepts float', 1.5);
expect_valid($triple, 'int|float|string accepts string', 'x');
expect_invalid($triple, 'int|float|string rejects bool', true);
expect_invalid($triple, 'int|float|string rejects null', null);
expect_invalid($triple, 'int|float|string rejects array', []);

$classes = new UnionClasses;
expect_valid($classes, 'Alpha|Beta accepts AlphaImpl', new AlphaImpl);
expect_valid($classes, 'Alpha|Beta accepts BetaImpl', new BetaImpl);
expect_valid($classes, 'Alpha|Beta accepts BothImpl', new BothImpl);
expect_invalid($classes, 'Alpha|Beta rejects OtherClass', new OtherClass);
expect_invalid($classes, 'Alpha|Beta rejects stdClass', new stdClass);

$lists = new UnionLists;
expect_valid($lists, 'int[]|string[] accepts empty list', []);
expect_valid($lists, 'int[]|string[] accepts int list', [1, 2]);
expect_valid($lists, 'int[]|string[] accepts string list', ['a', 'b']);
expect_invalid($lists, 'int[]|string[] rejects mixed list', [1, 'a']);
expect_invalid($lists, 'int[]|string[] rejects associative int array', ['x' => 1]);
expect_invalid($lists, 'int[]|string[] rejects float list', [1.5]);
expect_invalid($lists, 'int[]|string[] rejects scalar', 1);

$arrayObject = new UnionArrayObject;
expect_valid($arrayObject, 'array|object accepts list', [1, 2]);
expect_valid($arrayObject, 'array|object accepts associative array', ['a' => 1]);
expect_valid($arrayObject, 'array|object accepts object', new stdClass);
expect_invalid($arrayObject, 'array|object rejects int', 1);
expect_invalid($arrayObject, 'array|object rejects string', 'x');
expect_invalid($arrayObject, 'array|object rejects null', null);

$nullInt = new UnionNullInt;
expect_valid($nullInt, 'null|int accepts null', null);
expect_valid($nullInt, 'null|int accepts int', 42);
expect_invalid($nullInt, 'null|int rejects false', false);
expect_invalid($nullInt, 'null|int rejects string', '42');
expect_invalid($nullInt, 'null|int rejects float', 1.5);
expect_invalid($nullInt, 'null|int rejects array', []);

?>
--EXPECT--
valid ok: int|string accepts int
valid ok: int|string accepts zero
valid ok: int|string accepts negative int
valid ok: int|string accepts string
valid ok: int|string accepts empty string
valid ok: int|string accepts numeric string
invalid ok: int|string rejects float
invalid ok: int|string rejects true
invalid ok: int|string rejects false
invalid ok: int|string rejects null
invalid ok: int|string rejects array
invalid ok: int|string rejects object
valid ok: float|bool accepts float
valid ok: float|bool accepts negative float
valid ok: float|bool accepts true
valid ok: float|bool accepts false
invalid ok: float|bool rejects int
invalid ok: float|bool rejects zero
invalid ok: float|bool rejects string
invalid ok: float|bool rejects null
invalid ok: float|bool rejects array
valid ok: int|float|string accepts int
valid ok: int|float|string accepts float
valid ok: int|float|string accepts string
invalid ok: int|float|string rejects bool
invalid ok: int|float|string rejects null
invalid ok: int|float|string rejects array
valid ok: Alpha|Beta accepts AlphaImpl
valid ok: Alpha|Beta accepts BetaImpl
valid ok: Alpha|Beta accepts BothImpl
invalid ok: Alpha|Beta rejects OtherClass
invalid ok: Alpha|Beta rejects stdClass
valid ok: int[]|string[] accepts empty list
valid ok: int[]|string[] accepts int list
valid ok: int[]|string[] accepts string list
invalid ok: int[]|string[] rejects mixed list
invalid ok: int[]|string[] rejects associative int array
invalid ok: int[]|string[] rejects float list
invalid ok: int[]|string[] rejects scalar
valid ok: array|object accepts list
valid ok: array|object accepts associative array
valid ok: array|object accepts object
invalid ok: array|object rejects int
invalid ok: array|object rejects string
invalid ok: array|object rejects null
valid ok: null|int accepts null
valid ok: null|int accepts int
invalid ok: null|int rejects false
invalid ok: null|int rejects string
invalid ok: null|int rejects float
invalid ok: null|int rejects array
