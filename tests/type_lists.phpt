--TEST--
Type: lists, nested lists, list semantics, and plain array contrast
--EXTENSIONS--
type
--FILE--
<?php

class IntListProp     { #[Type('int[]')]     public $v; }
class StringListProp  { #[Type('string[]')]  public $v; }
class IntMatrixProp   { #[Type('int[][]')]   public $v; }
class StringMatrixProp{ #[Type('string[][]')] public $v; }
class IntCubeProp     { #[Type('int[][][]')] public $v; }
class AnyArrayProp    { #[Type('array')]     public $v; }
class IntListAppend   { #[Type('int[]')]     public $v = []; }
class MatrixAppend    { #[Type('int[][]')]   public $v = []; }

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

$ints = new IntListProp;
expect_valid($ints, 'int[] empty list', []);
expect_valid($ints, 'int[] list', [1, 2, 3]);
expect_valid($ints, 'int[] explicit sequential keys', [0 => 1, 1 => 2]);
expect_invalid($ints, 'int[] reject string key', ['a' => 1]);
expect_invalid($ints, 'int[] reject integer key starting at 1', [1 => 1]);
expect_invalid($ints, 'int[] reject reordered keys', [1 => 2, 0 => 1]);
expect_invalid($ints, 'int[] reject gap', [0 => 1, 2 => 2]);
expect_invalid($ints, 'int[] reject negative key', [-1 => 1]);
expect_invalid($ints, 'int[] reject mixed element types', [1, 'two']);
expect_invalid($ints, 'int[] reject float element', [1.5]);
expect_invalid($ints, 'int[] reject non-array int', 1);
expect_invalid($ints, 'int[] reject non-array string', '1');
expect_invalid($ints, 'int[] reject non-array null', null);
expect_invalid($ints, 'int[] reject non-array object', new stdClass);

$strings = new StringListProp;
expect_valid($strings, 'string[] empty list', []);
expect_valid($strings, 'string[] list', ['a', 'b']);
expect_valid($strings, 'string[] explicit sequential keys', [0 => 'a', 1 => 'b']);
expect_invalid($strings, 'string[] reject associative', ['key' => 'a']);
expect_invalid($strings, 'string[] reject gap', [1 => 'a']);
expect_invalid($strings, 'string[] reject reordered keys', [1 => 'b', 0 => 'a']);
expect_invalid($strings, 'string[] reject int element', ['a', 1]);
expect_invalid($strings, 'string[] reject non-array', 'abc');

$matrix = new IntMatrixProp;
expect_valid($matrix, 'int[][] empty outer', []);
expect_valid($matrix, 'int[][] empty rows', [[], []]);
expect_valid($matrix, 'int[][] list of lists', [[1, 2], [3, 4]]);
expect_valid($matrix, 'int[][] jagged lists', [[1], [], [2, 3]]);
expect_invalid($matrix, 'int[][] reject flat list', [1, 2]);
expect_invalid($matrix, 'int[][] reject associative outer', ['row' => [1, 2]]);
expect_invalid($matrix, 'int[][] reject non-list inner', [[1], [1 => 2]]);
expect_invalid($matrix, 'int[][] reject inner associative', [['x' => 1]]);
expect_invalid($matrix, 'int[][] reject bad inner element', [[1], ['x']]);
expect_invalid($matrix, 'int[][] reject non-array element', [[1], 2]);

$stringMatrix = new StringMatrixProp;
expect_valid($stringMatrix, 'string[][] list of string lists', [['a', 'b'], ['c']]);
expect_valid($stringMatrix, 'string[][] empty', []);
expect_invalid($stringMatrix, 'string[][] reject inner associative', [['a'], ['x' => 'b']]);
expect_invalid($stringMatrix, 'string[][] reject int element', [['a'], [1]]);

$cube = new IntCubeProp;
expect_valid($cube, 'int[][][] empty', []);
expect_valid($cube, 'int[][][] nested lists', [[[1]], [[2, 3], []]]);
expect_valid($cube, 'int[][][] with empty outer-level row', [[[]]]);
expect_invalid($cube, 'int[][][] reject wrong depth', [[1]]);
expect_invalid($cube, 'int[][][] reject non-list inner', [[[1]], [[2 => 3]]]);
expect_invalid($cube, 'int[][][] reject non-int leaf', [[['x']]]);

$any = new AnyArrayProp;
expect_valid($any, 'array accepts associative array', ['a' => 1, 'b' => 2]);
expect_valid($any, 'array accepts gap keys', [1 => 'one', 5 => 'five']);
expect_valid($any, 'array accepts reordered keys', [1 => 2, 0 => 1]);
expect_valid($any, 'array accepts nested arbitrary arrays', [[1 => ['x' => 2]]]);
expect_valid($any, 'array accepts empty array', []);
expect_invalid($any, 'array rejects int', 1);
expect_invalid($any, 'array rejects string', 'x');
expect_invalid($any, 'array rejects null', null);
expect_invalid($any, 'array rejects object', new stdClass);

$append = new IntListAppend;
$append->v[] = 10;
$append->v[] = 20;
echo "valid ok: int[] append valid values\n";
try {
    $append->v[] = 'bad';
    echo "UNEXPECTED ACCEPT: int[] append bad element\n";
} catch (TypeError $e) {
    echo "invalid ok: int[] append rejects bad element\n";
}
try {
    $append->v['key'] = 30;
    echo "UNEXPECTED ACCEPT: int[] string key write\n";
} catch (TypeError $e) {
    echo "invalid ok: int[] rejects string key write\n";
}
try {
    $append->v[5] = 30;
    echo "UNEXPECTED ACCEPT: int[] gap write\n";
} catch (TypeError $e) {
    echo "invalid ok: int[] rejects gap write\n";
}

$matrixAppend = new MatrixAppend;
$matrixAppend->v[] = [1, 2];
echo "valid ok: int[][] append valid row\n";
try {
    $matrixAppend->v[] = [1 => 2];
    echo "UNEXPECTED ACCEPT: int[][] append non-list row\n";
} catch (TypeError $e) {
    echo "invalid ok: int[][] append rejects non-list row\n";
}
try {
    $matrixAppend->v[] = ['bad'];
    echo "UNEXPECTED ACCEPT: int[][] append bad row\n";
} catch (TypeError $e) {
    echo "invalid ok: int[][] append rejects bad row element\n";
}

?>
--EXPECT--
valid ok: int[] empty list
valid ok: int[] list
valid ok: int[] explicit sequential keys
invalid ok: int[] reject string key
invalid ok: int[] reject integer key starting at 1
invalid ok: int[] reject reordered keys
invalid ok: int[] reject gap
invalid ok: int[] reject negative key
invalid ok: int[] reject mixed element types
invalid ok: int[] reject float element
invalid ok: int[] reject non-array int
invalid ok: int[] reject non-array string
invalid ok: int[] reject non-array null
invalid ok: int[] reject non-array object
valid ok: string[] empty list
valid ok: string[] list
valid ok: string[] explicit sequential keys
invalid ok: string[] reject associative
invalid ok: string[] reject gap
invalid ok: string[] reject reordered keys
invalid ok: string[] reject int element
invalid ok: string[] reject non-array
valid ok: int[][] empty outer
valid ok: int[][] empty rows
valid ok: int[][] list of lists
valid ok: int[][] jagged lists
invalid ok: int[][] reject flat list
invalid ok: int[][] reject associative outer
invalid ok: int[][] reject non-list inner
invalid ok: int[][] reject inner associative
invalid ok: int[][] reject bad inner element
invalid ok: int[][] reject non-array element
valid ok: string[][] list of string lists
valid ok: string[][] empty
invalid ok: string[][] reject inner associative
invalid ok: string[][] reject int element
valid ok: int[][][] empty
valid ok: int[][][] nested lists
valid ok: int[][][] with empty outer-level row
invalid ok: int[][][] reject wrong depth
invalid ok: int[][][] reject non-list inner
invalid ok: int[][][] reject non-int leaf
valid ok: array accepts associative array
valid ok: array accepts gap keys
valid ok: array accepts reordered keys
valid ok: array accepts nested arbitrary arrays
valid ok: array accepts empty array
invalid ok: array rejects int
invalid ok: array rejects string
invalid ok: array rejects null
invalid ok: array rejects object
valid ok: int[] append valid values
invalid ok: int[] append rejects bad element
invalid ok: int[] rejects string key write
invalid ok: int[] rejects gap write
valid ok: int[][] append valid row
invalid ok: int[][] append rejects non-list row
invalid ok: int[][] append rejects bad row element
