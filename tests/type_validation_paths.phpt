--TEST--
Type: deferred path reporting, single-pass list errors, and shared-array memoization
--EXTENSIONS--
type
--FILE--
<?php

class PathBox {
    #[Type('int[] | string[]')] public array $union = [];
    #[Type('int[][]')] public array $matrix = [];
    #[Type('string[][][]')] public array $cube = [];
}

function failure(callable $fn): string
{
    try {
        $fn();
        return 'ok';
    } catch (TypeError $e) {
        return $e->getMessage();
    }
}

$box = new PathBox;

$box->union = [1, 2, 3];
echo "union valid\n";
$box->union = ['one', 'two'];
echo "union second arm valid\n";

echo failure(fn() => $box->union = [1, 2, true]), "\n";
echo failure(fn() => $box->union = [1, 2, 3.5]), "\n";
echo failure(fn() => $box->union = [true, 'two']), "\n";

echo failure(fn() => $box->matrix = ['row' => [1]]), "\n";
echo failure(fn() => $box->matrix = [[0 => 1, 2 => 2]]), "\n";
echo failure(fn() => $box->matrix = [[1], [1 => 2]]), "\n";
echo failure(fn() => $box->matrix = [[1], ['key' => 2]]), "\n";
echo failure(fn() => $box->matrix = [[1, 'bad'], [2]]), "\n";

$longKey = str_repeat('k', 50);
echo failure(fn() => $box->matrix = [[$longKey => 1]]), "\n";

$goodRow = [1, 2, 3];
$badRow = [1, 'bad', 3];

$box->matrix = [$goodRow, $goodRow, $goodRow];
echo "shared valid rows: ", ($box->matrix === [$goodRow, $goodRow, $goodRow] ? 'ok' : 'bad'), "\n";
echo failure(fn() => $box->matrix = [$goodRow, $goodRow, $badRow, $badRow]), "\n";
echo failure(fn() => $box->matrix = [$goodRow, $badRow, $goodRow]), "\n";

$row = ['a', 'b'];
$plane = [$row, $row];
$box->cube = [$plane, $plane];
echo "shared nested values: ", ($box->cube === [$plane, $plane] ? 'ok' : 'bad'), "\n";

$badPlane = [$row, ['x', 1]];
echo failure(fn() => $box->cube = [$plane, $badPlane]), "\n";

$badShared = ['x'];
$box->matrix = [];
echo failure(fn() => $box->matrix = [$badShared, $badShared, [1]]), "\n";

function typedArgument(#[Type('int[][]')] array $value): void {}
echo failure(fn() => typedArgument([$goodRow, [0 => 1, 2 => 2]])), "\n";

class ReturnRows {
    #[TypeReturn('int[][]')]
    public function rows(): array
    {
        return [[1], ['bad' => 2]];
    }
}
echo failure(fn() => (new ReturnRows)->rows()), "\n";

?>
--EXPECT--
union valid
union second arm valid
Cannot assign true to property PathBox::$union of type int[] | string[] (at [2])
Cannot assign float to property PathBox::$union of type int[] | string[] (at [2])
Cannot assign true to property PathBox::$union of type int[] | string[] (at [0])
Cannot assign non-list array to property PathBox::$matrix of type int[][] (at ["row"])
Cannot assign non-list array to property PathBox::$matrix of type int[][] (at [0][2])
Cannot assign non-list array to property PathBox::$matrix of type int[][] (at [1][1])
Cannot assign non-list array to property PathBox::$matrix of type int[][] (at [1]["key"])
Cannot assign string to property PathBox::$matrix of type int[][] (at [0][1])
Cannot assign non-list array to property PathBox::$matrix of type int[][] (at [0]["kkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkk..."])
shared valid rows: ok
Cannot assign string to property PathBox::$matrix of type int[][] (at [2][1])
Cannot assign string to property PathBox::$matrix of type int[][] (at [1][1])
shared nested values: ok
Cannot assign int to property PathBox::$cube of type string[][][] (at [1][1][1])
Cannot assign string to property PathBox::$matrix of type int[][] (at [0][0])
typedArgument(): Argument #1 ($value) must be of type int[][], non-list array given at [1][2]
ReturnRows::rows(): Return value must be of type int[][], non-list array given at [1]["bad"]
