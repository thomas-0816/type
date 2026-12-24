--TEST--
Type: array, object, callable, iterable, mixed, null, true, false, void, never, resource
--EXTENSIONS--
type
--FILE--
<?php

class ArrayProp    { #[Type('array')]    public $v; }
class ObjectProp   { #[Type('object')]   public $v; }
class CallableProp { #[Type('callable')] public $v; }
class IterableProp { #[Type('iterable')] public $v; }
class MixedProp    { #[Type('mixed')]    public $v; }
class NullProp     { #[Type('null')]     public $v; }
class TrueProp     { #[Type('true')]     public $v; }
class FalseProp    { #[Type('false')]    public $v; }
class VoidProp     { #[Type('void')]     public $v; }
class NeverProp    { #[Type('never')]    public $v; }
class ResourceProp { #[Type('resource')] public $v; }

class CallableTarget
{
    public function method(): void {}
    public static function staticMethod(): void {}
}

class Invokable
{
    public function __invoke(): void {}
}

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

$std = new stdClass;
$target = new CallableTarget;
$invokable = new Invokable;
$resource = fopen('php://memory', 'r+');

$array = new ArrayProp;
expect_valid($array, 'array empty', []);
expect_valid($array, 'array list', [1, 2, 3]);
expect_valid($array, 'array associative', ['a' => 1]);
expect_valid($array, 'array sparse keys', [1 => 'one', 5 => 'five']);
expect_valid($array, 'array nested', [[1], ['a' => [2]]]);
expect_invalid($array, 'array rejects int', 1);
expect_invalid($array, 'array rejects string', 'array');
expect_invalid($array, 'array rejects null', null);
expect_invalid($array, 'array rejects object', $std);

$object = new ObjectProp;
expect_valid($object, 'object stdClass', $std);
expect_valid($object, 'object ArrayObject', new ArrayObject([1]));
expect_valid($object, 'object invokable', $invokable);
expect_invalid($object, 'object rejects array', []);
expect_invalid($object, 'object rejects int', 1);
expect_invalid($object, 'object rejects string', 'x');
expect_invalid($object, 'object rejects null', null);

$callable = new CallableProp;
expect_valid($callable, 'callable closure', fn() => 1);
expect_valid($callable, 'callable function name', 'strlen');
expect_valid($callable, 'callable array method', [$target, 'method']);
expect_valid($callable, 'callable array static', [CallableTarget::class, 'staticMethod']);
expect_valid($callable, 'callable static string', 'CallableTarget::staticMethod');
expect_valid($callable, 'callable invokable object', $invokable);
expect_invalid($callable, 'callable rejects unknown function', 'no_such_function_xyz');
expect_invalid($callable, 'callable rejects unknown method', [$target, 'missing']);
expect_invalid($callable, 'callable rejects int', 1);
expect_invalid($callable, 'callable rejects null', null);
expect_invalid($callable, 'callable rejects non-invokable object', $std);

$iterable = new IterableProp;
$generator = (static function () { yield 1; })();
expect_valid($iterable, 'iterable list', [1, 2]);
expect_valid($iterable, 'iterable associative', ['a' => 1]);
expect_valid($iterable, 'iterable Generator', $generator);
expect_valid($iterable, 'iterable ArrayIterator', new ArrayIterator([1, 2]));
expect_invalid($iterable, 'iterable rejects stdClass', $std);
expect_invalid($iterable, 'iterable rejects int', 1);
expect_invalid($iterable, 'iterable rejects string', 'x');
expect_invalid($iterable, 'iterable rejects null', null);

$mixed = new MixedProp;
expect_valid($mixed, 'mixed null', null);
expect_valid($mixed, 'mixed true', true);
expect_valid($mixed, 'mixed false', false);
expect_valid($mixed, 'mixed int', 1);
expect_valid($mixed, 'mixed float', 1.5);
expect_valid($mixed, 'mixed string', 'x');
expect_valid($mixed, 'mixed list', [1, 2]);
expect_valid($mixed, 'mixed associative', ['a' => 1]);
expect_valid($mixed, 'mixed object', $std);
expect_valid($mixed, 'mixed resource', $resource);
expect_valid($mixed, 'mixed closure', fn() => 1);

$null = new NullProp;
expect_valid($null, 'null null', null);
expect_invalid($null, 'null rejects false', false);
expect_invalid($null, 'null rejects zero', 0);
expect_invalid($null, 'null rejects empty string', '');
expect_invalid($null, 'null rejects string null', 'null');
expect_invalid($null, 'null rejects array', []);
expect_invalid($null, 'null rejects object', $std);

$true = new TrueProp;
expect_valid($true, 'true true', true);
expect_invalid($true, 'true rejects false', false);
expect_invalid($true, 'true rejects int 1', 1);
expect_invalid($true, 'true rejects string 1', '1');
expect_invalid($true, 'true rejects null', null);
expect_invalid($true, 'true rejects array', []);

$false = new FalseProp;
expect_valid($false, 'false false', false);
expect_invalid($false, 'false rejects true', true);
expect_invalid($false, 'false rejects int 0', 0);
expect_invalid($false, 'false rejects empty string', '');
expect_invalid($false, 'false rejects null', null);
expect_invalid($false, 'false rejects array', []);

$void = new VoidProp;
expect_valid($void, 'void null', null);
expect_invalid($void, 'void rejects false', false);
expect_invalid($void, 'void rejects zero', 0);
expect_invalid($void, 'void rejects empty string', '');
expect_invalid($void, 'void rejects array', []);
expect_invalid($void, 'void rejects object', $std);

$never = new NeverProp;
expect_invalid($never, 'never rejects null', null);
expect_invalid($never, 'never rejects false', false);
expect_invalid($never, 'never rejects zero', 0);
expect_invalid($never, 'never rejects string', '');
expect_invalid($never, 'never rejects array', []);
expect_invalid($never, 'never rejects object', $std);

$res = new ResourceProp;
expect_valid($res, 'resource open stream', $resource);
expect_invalid($res, 'resource rejects int', 1);
expect_invalid($res, 'resource rejects string', 'x');
expect_invalid($res, 'resource rejects null', null);
expect_invalid($res, 'resource rejects array', []);
expect_invalid($res, 'resource rejects object', $std);
fclose($resource);

?>
--EXPECT--
valid ok: array empty
valid ok: array list
valid ok: array associative
valid ok: array sparse keys
valid ok: array nested
invalid ok: array rejects int
invalid ok: array rejects string
invalid ok: array rejects null
invalid ok: array rejects object
valid ok: object stdClass
valid ok: object ArrayObject
valid ok: object invokable
invalid ok: object rejects array
invalid ok: object rejects int
invalid ok: object rejects string
invalid ok: object rejects null
valid ok: callable closure
valid ok: callable function name
valid ok: callable array method
valid ok: callable array static
valid ok: callable static string
valid ok: callable invokable object
invalid ok: callable rejects unknown function
invalid ok: callable rejects unknown method
invalid ok: callable rejects int
invalid ok: callable rejects null
invalid ok: callable rejects non-invokable object
valid ok: iterable list
valid ok: iterable associative
valid ok: iterable Generator
valid ok: iterable ArrayIterator
invalid ok: iterable rejects stdClass
invalid ok: iterable rejects int
invalid ok: iterable rejects string
invalid ok: iterable rejects null
valid ok: mixed null
valid ok: mixed true
valid ok: mixed false
valid ok: mixed int
valid ok: mixed float
valid ok: mixed string
valid ok: mixed list
valid ok: mixed associative
valid ok: mixed object
valid ok: mixed resource
valid ok: mixed closure
valid ok: null null
invalid ok: null rejects false
invalid ok: null rejects zero
invalid ok: null rejects empty string
invalid ok: null rejects string null
invalid ok: null rejects array
invalid ok: null rejects object
valid ok: true true
invalid ok: true rejects false
invalid ok: true rejects int 1
invalid ok: true rejects string 1
invalid ok: true rejects null
invalid ok: true rejects array
valid ok: false false
invalid ok: false rejects true
invalid ok: false rejects int 0
invalid ok: false rejects empty string
invalid ok: false rejects null
invalid ok: false rejects array
valid ok: void null
invalid ok: void rejects false
invalid ok: void rejects zero
invalid ok: void rejects empty string
invalid ok: void rejects array
invalid ok: void rejects object
invalid ok: never rejects null
invalid ok: never rejects false
invalid ok: never rejects zero
invalid ok: never rejects string
invalid ok: never rejects array
invalid ok: never rejects object
valid ok: resource open stream
invalid ok: resource rejects int
invalid ok: resource rejects string
invalid ok: resource rejects null
invalid ok: resource rejects array
invalid ok: resource rejects object
