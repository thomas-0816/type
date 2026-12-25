--TEST--
Param and Returns attributes on functions, methods, and parameters
--EXTENSIONS--
type
--FILE--
<?php

class Foo {}

#[Param(foo: 'int | string')]
#[Param(bar: 'string[]')]
#[Returns('string[]')]
function combine(mixed $foo, array $bar): array
{
    return $bar;
}

#[Param('int', 'string[]')]
function positional_types(mixed $a, mixed $b): void {}

function parameter_attrs(
    #[Param('int[] | string[]')] mixed $a,
    #[Param('float')] mixed $b
): void {}

function param_default(#[Param('int')] mixed $a = null): void {}

class MethodValidator
{
    #[Param(items: 'int[]')]
    #[Returns('string[]')]
    public function stringify(array $items): array
    {
        return array_map(static fn (int $item): string => (string) $item, $items);
    }

    #[Param('string[]')]
    public static function acceptStrings(array $values): void {}

    #[Returns('string[]')]
    public function badReturn(): array
    {
        return [1];
    }
}

#[Returns('string[] | Foo[]')]
function stringOrFoo(bool $foo): array
{
    return $foo ? [new Foo] : ['a'];
}

#[Returns('string[] | Foo[]')]
function invalidReturn(): array
{
    return [new stdClass];
}

#[Returns('?int')]
function nullableReturn(mixed $value): mixed
{
    return $value;
}

#[Returns('void')]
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

expect_valid_call('Param named attrs accepts int and string list', fn () => combine(1, ['a']));
expect_valid_call('Param named attrs accepts string and empty list', fn () => combine('x', []));
expect_valid_call('Param named attrs supports named call args', fn () => combine(bar: ['a'], foo: 'x'));
expect_invalid_call('Param named attrs rejects float', fn () => combine(1.5, ['a']));
expect_invalid_call('Param named attrs rejects invalid list', fn () => combine(1, [1]));
expect_invalid_call('Param named attrs rejects associative list', fn () => combine(1, ['k' => 'a']));

expect_valid_call('Param positional attrs accepts valid arguments', fn () => positional_types(1, ['a']));
expect_invalid_call('Param positional attrs rejects first argument', fn () => positional_types('1', ['a']));
expect_invalid_call('Param positional attrs rejects second argument', fn () => positional_types(1, [1]));

expect_valid_call('parameter Param accepts int list and float', fn () => parameter_attrs([1, 2], 1.5));
expect_valid_call('parameter Param accepts string list and zero float', fn () => parameter_attrs(['a'], 0.0));
expect_invalid_call('parameter Param rejects mixed list', fn () => parameter_attrs([1, 'a'], 1.5));
expect_valid_call('parameter Param accepts int for float', fn () => parameter_attrs([1], 1));
expect_invalid_call('parameter Param rejects scalar list arg', fn () => parameter_attrs('not-array', 1.5));

expect_valid_call('parameter Param default arg is accepted', fn () => param_default());
expect_valid_call('parameter Param explicit valid arg', fn () => param_default(10));
expect_invalid_call('parameter Param explicit invalid arg', fn () => param_default('10'));

$validator = new MethodValidator;
expect_valid_call('method Param and Returns accept valid call', fn () => $validator->stringify([1, 2]));
expect_invalid_call('method Param rejects invalid argument', fn () => $validator->stringify(['a']));
expect_invalid_call('method Returns rejects invalid return', fn () => $validator->badReturn());
expect_valid_call('static method parameter Param accepts string list', fn () => MethodValidator::acceptStrings(['a', 'b']));
expect_invalid_call('static method parameter Param rejects bad list', fn () => MethodValidator::acceptStrings(['a', 1]));

expect_valid_call('Returns union accepts string list', fn () => stringOrFoo(false));
expect_valid_call('Returns union accepts class list', fn () => stringOrFoo(true));
expect_invalid_call('Returns union rejects invalid list', fn () => invalidReturn());

expect_valid_call('Returns nullable int accepts int', fn () => nullableReturn(5));
expect_valid_call('Returns nullable int accepts null', fn () => nullableReturn(null));
expect_invalid_call('Returns nullable int rejects string', fn () => nullableReturn('5'));
expect_invalid_call('Returns nullable int rejects float', fn () => nullableReturn(1.5));

expect_valid_call('Returns void accepts void function', fn () => voidReturn());

?>
--EXPECT--
valid ok: Param named attrs accepts int and string list
valid ok: Param named attrs accepts string and empty list
valid ok: Param named attrs supports named call args
invalid ok: Param named attrs rejects float
invalid ok: Param named attrs rejects invalid list
invalid ok: Param named attrs rejects associative list
valid ok: Param positional attrs accepts valid arguments
invalid ok: Param positional attrs rejects first argument
invalid ok: Param positional attrs rejects second argument
valid ok: parameter Param accepts int list and float
valid ok: parameter Param accepts string list and zero float
invalid ok: parameter Param rejects mixed list
valid ok: parameter Param accepts int for float
invalid ok: parameter Param rejects scalar list arg
valid ok: parameter Param default arg is accepted
valid ok: parameter Param explicit valid arg
invalid ok: parameter Param explicit invalid arg
valid ok: method Param and Returns accept valid call
invalid ok: method Param rejects invalid argument
invalid ok: method Returns rejects invalid return
valid ok: static method parameter Param accepts string list
invalid ok: static method parameter Param rejects bad list
valid ok: Returns union accepts string list
valid ok: Returns union accepts class list
invalid ok: Returns union rejects invalid list
valid ok: Returns nullable int accepts int
valid ok: Returns nullable int accepts null
invalid ok: Returns nullable int rejects string
invalid ok: Returns nullable int rejects float
valid ok: Returns void accepts void function
