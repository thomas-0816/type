--TEST--
Type: string literals
--EXTENSIONS--
type
--FILE--
<?php

class SortDirectionProp { #[Type('"asc"|"desc"')]         public $v; }
class SingleLiteralProp { #[Type('"asc"')]                public $v; }
class SpacedLiteralProp { #[Type('  "asc"  |  "desc"  ')] public $v; }
class SingleQuoteProp   { #[Type("'asc'|'desc'")]         public $v; }
class LiteralListProp   { #[Type('("asc" | "desc")[]')]   public $v; }
class MixedLiteralProp  { #[Type('int | "asc" | null')]   public $v; }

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

$sort = new SortDirectionProp;
expect_valid($sort, 'asc accepts asc', 'asc');
expect_valid($sort, 'asc accepts desc', 'desc');
expect_invalid($sort, 'asc rejects uppercase', 'ASC');
expect_invalid($sort, 'asc rejects longer string', 'ascending');
expect_invalid($sort, 'asc rejects leading space', ' asc');
expect_invalid($sort, 'asc rejects trailing space', 'asc ');
expect_invalid($sort, 'asc rejects empty string', '');
expect_invalid($sort, 'asc rejects int', 1);
expect_invalid($sort, 'asc rejects null', null);
expect_invalid($sort, 'asc rejects bool', true);
expect_invalid($sort, 'asc rejects array', ['asc']);
expect_invalid($sort, 'asc rejects object', new stdClass);

$single = new SingleLiteralProp;
expect_valid($single, 'single literal accepts asc', 'asc');
expect_invalid($single, 'single literal rejects desc', 'desc');
expect_invalid($single, 'single literal rejects uppercase', 'ASC');

$spaced = new SpacedLiteralProp;
expect_valid($spaced, 'whitespace literal accepts asc', 'asc');
expect_valid($spaced, 'whitespace literal accepts desc', 'desc');
expect_invalid($spaced, 'whitespace literal rejects up', 'up');

$singleQuote = new SingleQuoteProp;
expect_valid($singleQuote, 'single-quoted literal accepts asc', 'asc');
expect_valid($singleQuote, 'single-quoted literal accepts desc', 'desc');
expect_invalid($singleQuote, 'single-quoted literal rejects up', 'up');

$list = new LiteralListProp;
expect_valid($list, 'literal list accepts empty', []);
expect_valid($list, 'literal list accepts asc and desc', ['asc', 'desc']);
expect_invalid($list, 'literal list rejects invalid element', ['asc', 'up']);
expect_invalid($list, 'literal list rejects associative', ['a' => 'asc']);
expect_invalid($list, 'literal list rejects scalar', 'asc');

$mixed = new MixedLiteralProp;
expect_valid($mixed, 'mixed literal accepts int', 1);
expect_valid($mixed, 'mixed literal accepts asc', 'asc');
expect_valid($mixed, 'mixed literal accepts null', null);
expect_invalid($mixed, 'mixed literal rejects desc', 'desc');
expect_invalid($mixed, 'mixed literal rejects float', 1.5);

#[\Type('"asc"|"desc"')]
#[\TypeReturn('"asc"|"desc"')]
function checkDirection(mixed $direction): mixed
{
    return $direction;
}

function check_valid_call(string $label, callable $call): void
{
    try {
        $call();
        echo "valid ok: $label\n";
    } catch (Throwable $e) {
        echo "UNEXPECTED ", get_class($e), ": $label (", $e->getMessage(), ")\n";
    }
}

function check_invalid_call(string $label, callable $call): void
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

check_valid_call('function literal accepts asc', fn () => checkDirection('asc'));
check_valid_call('function literal accepts desc', fn () => checkDirection('desc'));
check_invalid_call('function literal rejects uppercase', fn () => checkDirection('ASC'));
check_invalid_call('function literal rejects int', fn () => checkDirection(1));

?>
--EXPECT--
valid ok: asc accepts asc
valid ok: asc accepts desc
invalid ok: asc rejects uppercase
invalid ok: asc rejects longer string
invalid ok: asc rejects leading space
invalid ok: asc rejects trailing space
invalid ok: asc rejects empty string
invalid ok: asc rejects int
invalid ok: asc rejects null
invalid ok: asc rejects bool
invalid ok: asc rejects array
invalid ok: asc rejects object
valid ok: single literal accepts asc
invalid ok: single literal rejects desc
invalid ok: single literal rejects uppercase
valid ok: whitespace literal accepts asc
valid ok: whitespace literal accepts desc
invalid ok: whitespace literal rejects up
valid ok: single-quoted literal accepts asc
valid ok: single-quoted literal accepts desc
invalid ok: single-quoted literal rejects up
valid ok: literal list accepts empty
valid ok: literal list accepts asc and desc
invalid ok: literal list rejects invalid element
invalid ok: literal list rejects associative
invalid ok: literal list rejects scalar
valid ok: mixed literal accepts int
valid ok: mixed literal accepts asc
valid ok: mixed literal accepts null
invalid ok: mixed literal rejects desc
invalid ok: mixed literal rejects float
valid ok: function literal accepts asc
valid ok: function literal accepts desc
invalid ok: function literal rejects uppercase
invalid ok: function literal rejects int
