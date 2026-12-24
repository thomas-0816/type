--TEST--
Type: by-reference function arguments
--EXTENSIONS--
type
--FILE--
<?php
class Test {
    #[Type('int[] | string[]')] public array $values = [];
    #[Type('int[][]')] public array $matrix = [];
    #[Type('int')] public int $number = 0;
}

$t = new Test;
$t->values = [3, 1, 2];
sort($t->values);
var_dump($t->values);

function append_valid(&$x) { $x[] = 9; }
$t->values = [1, 2];
append_valid($t->values);
var_dump($t->values);

function set_invalid(&$x) { $x = [1, 'bad']; }
try {
    set_invalid($t->values);
    echo "unexpected\n";
} catch (TypeError $e) {
    echo $e->getMessage(), "\n";
}
var_dump($t->values);

$name = 'append_valid';
$t->values = [4, 5];
$name($t->values);
var_dump($t->values);

$t->matrix = [[3, 1, 2], [4]];
sort($t->matrix[0]);
var_dump($t->matrix);

function set_invalid_nested(&$x) { $x = ['bad']; }
try {
    set_invalid_nested($t->matrix[0]);
    echo "unexpected\n";
} catch (TypeError $e) {
    echo $e->getMessage(), "\n";
}
var_dump($t->matrix);

function leak(&$x) { $GLOBALS['leak'] = &$x; }
$t->values = [1, 2];
leak($t->values);
$leak[0] = 'bad';
var_dump($t->values);

function set_int(&$x) { $x = 42; }
set_int($t->number);
var_dump($t->number);

function set_int_invalid(&$x) { $x = '42'; }
try {
    set_int_invalid($t->number);
    echo "unexpected\n";
} catch (TypeError $e) {
    echo $e->getMessage(), "\n";
}
var_dump($t->number);

try {
    $ref = &$t->values;
    echo "unexpected\n";
} catch (TypeError $e) {
    echo $e->getMessage(), "\n";
}
--EXPECT--
array(3) {
  [0]=>
  int(1)
  [1]=>
  int(2)
  [2]=>
  int(3)
}
array(3) {
  [0]=>
  int(1)
  [1]=>
  int(2)
  [2]=>
  int(9)
}
Cannot assign string to property Test::$values of type int[] | string[] (at [1])
array(3) {
  [0]=>
  int(1)
  [1]=>
  int(2)
  [2]=>
  int(9)
}
array(3) {
  [0]=>
  int(4)
  [1]=>
  int(5)
  [2]=>
  int(9)
}
array(2) {
  [0]=>
  array(3) {
    [0]=>
    int(1)
    [1]=>
    int(2)
    [2]=>
    int(3)
  }
  [1]=>
  array(1) {
    [0]=>
    int(4)
  }
}
Cannot assign string to property Test::$matrix of type int[][] (at [0][0])
array(2) {
  [0]=>
  array(3) {
    [0]=>
    int(1)
    [1]=>
    int(2)
    [2]=>
    int(3)
  }
  [1]=>
  array(1) {
    [0]=>
    int(4)
  }
}
array(2) {
  [0]=>
  int(1)
  [1]=>
  int(2)
}
int(42)
Cannot assign string to property Test::$number of type int
int(42)
Cannot create a reference to property Test::$values of type int[] | string[]
