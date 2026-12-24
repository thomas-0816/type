--TEST--
Type: nullable shorthand ?T and null literal union
--EXTENSIONS--
type
--FILE--
<?php

class Foo {}
class FooChild extends Foo {}

class NullableIntProp     { #[Type('?int')]      public $v; }
class NullableStringProp  { #[Type('?string')]   public $v; }
class NullableFloatProp   { #[Type('?float')]    public $v; }
class NullableArrayProp   { #[Type('?array')]    public $v; }
class NullableFooProp     { #[Type('?Foo')]      public $v; }
class NullableIntListProp { #[Type('?(int[])')]  public $v; }
class IntOrNullProp       { #[Type('int | null')] public $v; }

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

$int = new NullableIntProp;
expect_valid($int, '?int accepts null', null);
expect_valid($int, '?int accepts zero', 0);
expect_valid($int, '?int accepts positive', 42);
expect_valid($int, '?int accepts negative', -1);
expect_invalid($int, '?int rejects string', '42');
expect_invalid($int, '?int rejects float', 1.0);
expect_invalid($int, '?int rejects true', true);
expect_invalid($int, '?int rejects array', []);
expect_invalid($int, '?int rejects object', new stdClass);

$string = new NullableStringProp;
expect_valid($string, '?string accepts null', null);
expect_valid($string, '?string accepts empty', '');
expect_valid($string, '?string accepts text', 'hello');
expect_valid($string, '?string accepts numeric string', '123');
expect_invalid($string, '?string rejects int', 1);
expect_invalid($string, '?string rejects float', 1.5);
expect_invalid($string, '?string rejects false', false);
expect_invalid($string, '?string rejects array', []);

$float = new NullableFloatProp;
expect_valid($float, '?float accepts null', null);
expect_valid($float, '?float accepts float', 1.5);
expect_valid($float, '?float accepts zero float', 0.0);
expect_valid($float, '?float accepts INF', INF);
expect_invalid($float, '?float rejects int', 1);
expect_invalid($float, '?float rejects string', '1.5');
expect_invalid($float, '?float rejects bool', true);
expect_invalid($float, '?float rejects array', []);

$array = new NullableArrayProp;
expect_valid($array, '?array accepts null', null);
expect_valid($array, '?array accepts list', [1, 2]);
expect_valid($array, '?array accepts associative', ['a' => 1]);
expect_valid($array, '?array accepts gap keys', [2 => 'two']);
expect_invalid($array, '?array rejects int', 1);
expect_invalid($array, '?array rejects string', 'x');
expect_invalid($array, '?array rejects true', true);
expect_invalid($array, '?array rejects object', new stdClass);

$foo = new NullableFooProp;
expect_valid($foo, '?Foo accepts null', null);
expect_valid($foo, '?Foo accepts Foo', new Foo);
expect_valid($foo, '?Foo accepts FooChild', new FooChild);
expect_invalid($foo, '?Foo rejects stdClass', new stdClass);
expect_invalid($foo, '?Foo rejects int', 1);
expect_invalid($foo, '?Foo rejects array', []);

$list = new NullableIntListProp;
expect_valid($list, '?(int[]) accepts null', null);
expect_valid($list, '?(int[]) accepts empty list', []);
expect_valid($list, '?(int[]) accepts int list', [1, 2]);
expect_invalid($list, '?(int[]) rejects mixed list', [1, 'a']);
expect_invalid($list, '?(int[]) rejects associative list', ['a' => 1]);
expect_invalid($list, '?(int[]) rejects gap list', [1 => 1]);
expect_invalid($list, '?(int[]) rejects int', 1);
expect_invalid($list, '?(int[]) rejects string', 'x');

$intOrNull = new IntOrNullProp;
expect_valid($intOrNull, 'int|null accepts null', null);
expect_valid($intOrNull, 'int|null accepts zero', 0);
expect_valid($intOrNull, 'int|null accepts positive', 42);
expect_valid($intOrNull, 'int|null accepts negative', -1);
expect_invalid($intOrNull, 'int|null rejects string', '42');
expect_invalid($intOrNull, 'int|null rejects float', 1.0);
expect_invalid($intOrNull, 'int|null rejects true', true);
expect_invalid($intOrNull, 'int|null rejects array', []);
expect_invalid($intOrNull, 'int|null rejects object', new stdClass);

?>
--EXPECT--
valid ok: ?int accepts null
valid ok: ?int accepts zero
valid ok: ?int accepts positive
valid ok: ?int accepts negative
invalid ok: ?int rejects string
invalid ok: ?int rejects float
invalid ok: ?int rejects true
invalid ok: ?int rejects array
invalid ok: ?int rejects object
valid ok: ?string accepts null
valid ok: ?string accepts empty
valid ok: ?string accepts text
valid ok: ?string accepts numeric string
invalid ok: ?string rejects int
invalid ok: ?string rejects float
invalid ok: ?string rejects false
invalid ok: ?string rejects array
valid ok: ?float accepts null
valid ok: ?float accepts float
valid ok: ?float accepts zero float
valid ok: ?float accepts INF
invalid ok: ?float rejects int
invalid ok: ?float rejects string
invalid ok: ?float rejects bool
invalid ok: ?float rejects array
valid ok: ?array accepts null
valid ok: ?array accepts list
valid ok: ?array accepts associative
valid ok: ?array accepts gap keys
invalid ok: ?array rejects int
invalid ok: ?array rejects string
invalid ok: ?array rejects true
invalid ok: ?array rejects object
valid ok: ?Foo accepts null
valid ok: ?Foo accepts Foo
valid ok: ?Foo accepts FooChild
invalid ok: ?Foo rejects stdClass
invalid ok: ?Foo rejects int
invalid ok: ?Foo rejects array
valid ok: ?(int[]) accepts null
valid ok: ?(int[]) accepts empty list
valid ok: ?(int[]) accepts int list
invalid ok: ?(int[]) rejects mixed list
invalid ok: ?(int[]) rejects associative list
invalid ok: ?(int[]) rejects gap list
invalid ok: ?(int[]) rejects int
invalid ok: ?(int[]) rejects string
valid ok: int|null accepts null
valid ok: int|null accepts zero
valid ok: int|null accepts positive
valid ok: int|null accepts negative
invalid ok: int|null rejects string
invalid ok: int|null rejects float
invalid ok: int|null rejects true
invalid ok: int|null rejects array
invalid ok: int|null rejects object
