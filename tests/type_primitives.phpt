--TEST--
Type: primitives and scalar aliases
--EXTENSIONS--
type
--FILE--
<?php

class IntProp        { #[Type('int')]     public $v; }
class IntegerProp    { #[Type('integer')] public $v; }
class FloatProp      { #[Type('float')]   public $v; }
class DoubleProp     { #[Type('double')]  public $v; }
class StringProp     { #[Type('string')]  public $v; }
class BoolProp       { #[Type('bool')]    public $v; }
class BooleanProp    { #[Type('boolean')] public $v; }
class ScalarProp     { #[Type('scalar')]  public $v; }
class NumericProp    { #[Type('numeric')] public $v; }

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

$int = new IntProp;
expect_valid($int, 'int 0', 0);
expect_valid($int, 'int positive', 42);
expect_valid($int, 'int negative', -7);
expect_valid($int, 'int PHP_INT_MAX', PHP_INT_MAX);
expect_invalid($int, 'int rejects float', 1.0);
expect_invalid($int, 'int rejects numeric string', '42');
expect_invalid($int, 'int rejects bool', true);
expect_invalid($int, 'int rejects null', null);
expect_invalid($int, 'int rejects array', [1]);
expect_invalid($int, 'int rejects object', new stdClass);

$integer = new IntegerProp;
expect_valid($integer, 'integer alias int', 123);
expect_valid($integer, 'integer alias negative', -1);
expect_invalid($integer, 'integer alias rejects float', 1.0);
expect_invalid($integer, 'integer alias rejects string', '123');
expect_invalid($integer, 'integer alias rejects null', null);

$float = new FloatProp;
expect_valid($float, 'float positive', 1.5);
expect_valid($float, 'float zero', 0.0);
expect_valid($float, 'float negative', -2.25);
expect_valid($float, 'float INF', INF);
expect_valid($float, 'float NAN', NAN);
expect_valid($float, 'float accepts int', 1);
expect_valid($float, 'float accepts zero int', 0);
expect_valid($float, 'float accepts negative int', -2);
expect_invalid($float, 'float rejects numeric string', '1.5');
expect_invalid($float, 'float rejects bool', true);
expect_invalid($float, 'float rejects null', null);
expect_invalid($float, 'float rejects array', [1.5]);
expect_invalid($float, 'float rejects object', new stdClass);

$double = new DoubleProp;
expect_valid($double, 'double alias float', 3.25);
expect_valid($double, 'double alias negative', -0.5);
expect_valid($double, 'double alias accepts int', 3);
expect_valid($double, 'double alias accepts zero int', 0);
expect_invalid($double, 'double alias rejects string', '3.25');
expect_invalid($double, 'double alias rejects null', null);

$string = new StringProp;
expect_valid($string, 'string empty', '');
expect_valid($string, 'string text', 'hello');
expect_valid($string, 'string numeric text', '123');
expect_invalid($string, 'string rejects int', 1);
expect_invalid($string, 'string rejects float', 1.5);
expect_invalid($string, 'string rejects bool', false);
expect_invalid($string, 'string rejects null', null);
expect_invalid($string, 'string rejects array', ['x']);
expect_invalid($string, 'string rejects object', new stdClass);

$bool = new BoolProp;
expect_valid($bool, 'bool true', true);
expect_valid($bool, 'bool false', false);
expect_invalid($bool, 'bool rejects int 0', 0);
expect_invalid($bool, 'bool rejects int 1', 1);
expect_invalid($bool, 'bool rejects empty string', '');
expect_invalid($bool, 'bool rejects string', 'true');
expect_invalid($bool, 'bool rejects null', null);
expect_invalid($bool, 'bool rejects array', []);

$boolean = new BooleanProp;
expect_valid($boolean, 'boolean alias true', true);
expect_valid($boolean, 'boolean alias false', false);
expect_invalid($boolean, 'boolean alias rejects int', 1);
expect_invalid($boolean, 'boolean alias rejects string', 'false');
expect_invalid($boolean, 'boolean alias rejects null', null);

$scalar = new ScalarProp;
expect_valid($scalar, 'scalar int', 10);
expect_valid($scalar, 'scalar float', 1.5);
expect_valid($scalar, 'scalar string', 'text');
expect_valid($scalar, 'scalar true', true);
expect_valid($scalar, 'scalar false', false);
expect_valid($scalar, 'scalar zero', 0);
expect_invalid($scalar, 'scalar rejects null', null);
expect_invalid($scalar, 'scalar rejects array', []);
expect_invalid($scalar, 'scalar rejects object', new stdClass);

$resource = fopen('php://memory', 'r+');
$numeric = new NumericProp;
expect_valid($numeric, 'numeric int', 42);
expect_valid($numeric, 'numeric zero', 0);
expect_valid($numeric, 'numeric negative int', -5);
expect_valid($numeric, 'numeric float', 1.5);
expect_valid($numeric, 'numeric negative float', -0.5);
expect_valid($numeric, 'numeric integer string', '123');
expect_valid($numeric, 'numeric negative string', '-45');
expect_valid($numeric, 'numeric float string', '1.5');
expect_valid($numeric, 'numeric exponent string', '1e3');
expect_invalid($numeric, 'numeric rejects non-numeric string', 'abc');
expect_invalid($numeric, 'numeric rejects empty string', '');
expect_invalid($numeric, 'numeric rejects trailing garbage', '12abc');
expect_invalid($numeric, 'numeric rejects true', true);
expect_invalid($numeric, 'numeric rejects false', false);
expect_invalid($numeric, 'numeric rejects null', null);
expect_invalid($numeric, 'numeric rejects array', [1]);
expect_invalid($numeric, 'numeric rejects object', new stdClass);
expect_invalid($scalar, 'scalar rejects resource', $resource);
expect_invalid($numeric, 'numeric rejects resource', $resource);
fclose($resource);

?>
--EXPECT--
valid ok: int 0
valid ok: int positive
valid ok: int negative
valid ok: int PHP_INT_MAX
invalid ok: int rejects float
invalid ok: int rejects numeric string
invalid ok: int rejects bool
invalid ok: int rejects null
invalid ok: int rejects array
invalid ok: int rejects object
valid ok: integer alias int
valid ok: integer alias negative
invalid ok: integer alias rejects float
invalid ok: integer alias rejects string
invalid ok: integer alias rejects null
valid ok: float positive
valid ok: float zero
valid ok: float negative
valid ok: float INF
valid ok: float NAN
valid ok: float accepts int
valid ok: float accepts zero int
valid ok: float accepts negative int
invalid ok: float rejects numeric string
invalid ok: float rejects bool
invalid ok: float rejects null
invalid ok: float rejects array
invalid ok: float rejects object
valid ok: double alias float
valid ok: double alias negative
valid ok: double alias accepts int
valid ok: double alias accepts zero int
invalid ok: double alias rejects string
invalid ok: double alias rejects null
valid ok: string empty
valid ok: string text
valid ok: string numeric text
invalid ok: string rejects int
invalid ok: string rejects float
invalid ok: string rejects bool
invalid ok: string rejects null
invalid ok: string rejects array
invalid ok: string rejects object
valid ok: bool true
valid ok: bool false
invalid ok: bool rejects int 0
invalid ok: bool rejects int 1
invalid ok: bool rejects empty string
invalid ok: bool rejects string
invalid ok: bool rejects null
invalid ok: bool rejects array
valid ok: boolean alias true
valid ok: boolean alias false
invalid ok: boolean alias rejects int
invalid ok: boolean alias rejects string
invalid ok: boolean alias rejects null
valid ok: scalar int
valid ok: scalar float
valid ok: scalar string
valid ok: scalar true
valid ok: scalar false
valid ok: scalar zero
invalid ok: scalar rejects null
invalid ok: scalar rejects array
invalid ok: scalar rejects object
valid ok: numeric int
valid ok: numeric zero
valid ok: numeric negative int
valid ok: numeric float
valid ok: numeric negative float
valid ok: numeric integer string
valid ok: numeric negative string
valid ok: numeric float string
valid ok: numeric exponent string
invalid ok: numeric rejects non-numeric string
invalid ok: numeric rejects empty string
invalid ok: numeric rejects trailing garbage
invalid ok: numeric rejects true
invalid ok: numeric rejects false
invalid ok: numeric rejects null
invalid ok: numeric rejects array
invalid ok: numeric rejects object
invalid ok: scalar rejects resource
invalid ok: numeric rejects resource
