--TEST--
Type: integers pass through for float types and float lists under strict_types
--EXTENSIONS--
type
--FILE--
<?php
declare(strict_types=1);

class FloatProp       { #[Type('float')]   public $v; }
class FloatListProp   { #[Type('float[]')] public $v = []; }
class FloatMatrixProp { #[Type('float[][]')] public $v = []; }

function type_of(mixed $v): string
{
    return get_debug_type($v);
}

$p = new FloatProp;
$p->v = 1;
echo $p->v, ':', type_of($p->v), "\n";
$p->v = -2;
echo $p->v, ':', type_of($p->v), "\n";
$p->v = 0;
echo $p->v, ':', type_of($p->v), "\n";

$list = new FloatListProp;
$src = [1, 2.5, 3];
$list->v = $src;
echo implode(',', array_map('get_debug_type', $list->v)), "\n";
echo implode(',', $list->v), "\n";
echo implode(',', array_map('get_debug_type', $src)), "\n";

$list->v[] = 4;
$list->v[0] = 5;
echo implode(',', $list->v), ' ', type_of($list->v[0]), ' ', type_of($list->v[1]), "\n";

$matrix = new FloatMatrixProp;
$matrix->v = [[1, 2], [3.5]];
echo type_of($matrix->v[0][0]), ' ', type_of($matrix->v[1][0]), "\n";
$matrix->v[] = [4, 5];
echo $matrix->v[2][1], ':', type_of($matrix->v[2][1]), "\n";

#[Type('float')]
function acceptsFloat(mixed $x): string
{
    return get_debug_type($x) . ':' . $x;
}

#[Type('float[]')]
#[TypeReturn('float[]')]
function acceptsFloatList(mixed $a): array
{
    return $a;
}

echo acceptsFloat(1), "\n";
$arr = [1, 2.0, 3];
$ret = acceptsFloatList($arr);
echo implode(',', array_map('get_debug_type', $ret)), "\n";
echo implode(',', array_map('get_debug_type', $arr)), "\n";

function expect_invalid(string $label, callable $call): void
{
    try {
        $call();
        echo "UNEXPECTED ACCEPT: $label\n";
    } catch (TypeError $e) {
        echo "invalid ok: $label\n";
    }
}

expect_invalid('float list rejects bool', fn () => $list->v = [1, true]);
expect_invalid('float matrix rejects string', fn () => $matrix->v = [[1], ['x']]);
expect_invalid('float rejects string', fn () => $p->v = '1.5');
?>
--EXPECT--
1:int
-2:int
0:int
int,float,int
1,2.5,3
int,float,int
5,2.5,3,4 int float
int float
5:int
int:1
int,float,int
int,float,int
invalid ok: float list rejects bool
invalid ok: float matrix rejects string
invalid ok: float rejects string
