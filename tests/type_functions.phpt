--TEST--
Type and TypeReturn attributes on functions, methods, and parameters
--EXTENSIONS--
type
--FILE--
<?php

class Foo {}

#[Type(foo: 'int | string', bar: 'string[]')]
#[TypeReturn('string[]')]
function combine(mixed $foo, array $bar): array
{
    return $bar;
}

#[Type('int', 'string[]')]
function positional_types(mixed $a, mixed $b): void {}

function parameter_attrs(
    #[Type('int[] | string[]')] mixed $a,
    #[Type('float')] mixed $b
): void {}

function param_default(#[Type('int')] mixed $a = null): void {}

class MethodValidator
{
    #[Type(items: 'int[]')]
    #[TypeReturn('string[]')]
    public function stringify(array $items): array
    {
        return array_map(static fn (int $item): string => (string) $item, $items);
    }

    #[Type('string[]')]
    public static function acceptStrings(array $values): void {}

    #[TypeReturn('string[]')]
    public function badReturn(): array
    {
        return [1];
    }
}

#[TypeReturn('string[] | Foo[]')]
function stringOrFoo(bool $foo): array
{
    return $foo ? [new Foo] : ['a'];
}

#[TypeReturn('string[] | Foo[]')]
function invalidReturn(): array
{
    return [new stdClass];
}

#[TypeReturn('?int')]
function nullableReturn(mixed $value): mixed
{
    return $value;
}

#[TypeReturn('void')]
function voidReturn(): void {}

function expect_valid_call(string $label, callable $call): void
{
    try {
        $call();
        echo "valid ok: $label\n";
    } catch (Throwable $e) {
        echo "UNEXPECTED ", get_class($e), ": $label (", $e->getMessage(), ")\n";
    }
}

function expect_invalid_call(string $label, callable $call): void
{
    try {
        $call();
        echo "UNEXPECTED ACCEPT: $label\n";
    } catch (TypeError $e) {
        echo "invalid ok: $label\n";
    } catch (Throwable $e) {
        echo "WRONG EXCEPTION ", get_class($e), ": $label (", $e->getMessage(), ")\n";
    }
}

expect_valid_call('Type named attrs accepts int and string list', fn () => combine(1, ['a']));
expect_valid_call('Type named attrs accepts string and empty list', fn () => combine('x', []));
expect_valid_call('Type named attrs supports named call args', fn () => combine(bar: ['a'], foo: 'x'));
expect_invalid_call('Type named attrs rejects float', fn () => combine(1.5, ['a']));
expect_invalid_call('Type named attrs rejects invalid list', fn () => combine(1, [1]));
expect_invalid_call('Type named attrs rejects associative list', fn () => combine(1, ['k' => 'a']));

expect_valid_call('Type positional attrs accepts valid arguments', fn () => positional_types(1, ['a']));
expect_invalid_call('Type positional attrs rejects first argument', fn () => positional_types('1', ['a']));
expect_invalid_call('Type positional attrs rejects second argument', fn () => positional_types(1, [1]));

expect_valid_call('parameter Type accepts int list and float', fn () => parameter_attrs([1, 2], 1.5));
expect_valid_call('parameter Type accepts string list and zero float', fn () => parameter_attrs(['a'], 0.0));
expect_invalid_call('parameter Type rejects mixed list', fn () => parameter_attrs([1, 'a'], 1.5));
expect_invalid_call('parameter Type rejects int for strict float', fn () => parameter_attrs([1], 1));
expect_invalid_call('parameter Type rejects scalar list arg', fn () => parameter_attrs('not-array', 1.5));

expect_valid_call('parameter Type default arg is accepted', fn () => param_default());
expect_valid_call('parameter Type explicit valid arg', fn () => param_default(10));
expect_invalid_call('parameter Type explicit invalid arg', fn () => param_default('10'));

$validator = new MethodValidator;
expect_valid_call('method Type and TypeReturn accept valid call', fn () => $validator->stringify([1, 2]));
expect_invalid_call('method Type rejects invalid argument', fn () => $validator->stringify(['a']));
expect_invalid_call('method TypeReturn rejects invalid return', fn () => $validator->badReturn());
expect_valid_call('static method parameter Type accepts string list', fn () => MethodValidator::acceptStrings(['a', 'b']));
expect_invalid_call('static method parameter Type rejects bad list', fn () => MethodValidator::acceptStrings(['a', 1]));

expect_valid_call('TypeReturn union accepts string list', fn () => stringOrFoo(false));
expect_valid_call('TypeReturn union accepts class list', fn () => stringOrFoo(true));
expect_invalid_call('TypeReturn union rejects invalid list', fn () => invalidReturn());

expect_valid_call('TypeReturn nullable int accepts int', fn () => nullableReturn(5));
expect_valid_call('TypeReturn nullable int accepts null', fn () => nullableReturn(null));
expect_invalid_call('TypeReturn nullable int rejects string', fn () => nullableReturn('5'));
expect_invalid_call('TypeReturn nullable int rejects float', fn () => nullableReturn(1.5));

expect_valid_call('TypeReturn void accepts void function', fn () => voidReturn());

?>
--EXPECT--
valid ok: Type named attrs accepts int and string list
valid ok: Type named attrs accepts string and empty list
valid ok: Type named attrs supports named call args
invalid ok: Type named attrs rejects float
invalid ok: Type named attrs rejects invalid list
invalid ok: Type named attrs rejects associative list
valid ok: Type positional attrs accepts valid arguments
invalid ok: Type positional attrs rejects first argument
invalid ok: Type positional attrs rejects second argument
valid ok: parameter Type accepts int list and float
valid ok: parameter Type accepts string list and zero float
invalid ok: parameter Type rejects mixed list
invalid ok: parameter Type rejects int for strict float
invalid ok: parameter Type rejects scalar list arg
valid ok: parameter Type default arg is accepted
valid ok: parameter Type explicit valid arg
invalid ok: parameter Type explicit invalid arg
valid ok: method Type and TypeReturn accept valid call
invalid ok: method Type rejects invalid argument
invalid ok: method TypeReturn rejects invalid return
valid ok: static method parameter Type accepts string list
invalid ok: static method parameter Type rejects bad list
valid ok: TypeReturn union accepts string list
valid ok: TypeReturn union accepts class list
invalid ok: TypeReturn union rejects invalid list
valid ok: TypeReturn nullable int accepts int
valid ok: TypeReturn nullable int accepts null
invalid ok: TypeReturn nullable int rejects string
invalid ok: TypeReturn nullable int rejects float
valid ok: TypeReturn void accepts void function
