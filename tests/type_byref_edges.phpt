--TEST--
Type: by-reference calls on nested paths and edge cases
--EXTENSIONS--
type
--FILE--
<?php
class Box {
    #[Type('int[]')] public array $a = [1, 2];
    #[Type('int[][]')] public array $m = [];
    #[Type('mixed')] public int $native = 5;
}

function noop(&$x) {}
function set_bad(&$x) { $x = ['bad']; }
function set_good(&$x) { $x = [7]; }
function set_string(&$x) { $x = '1'; }
function two(&$x, &$y) { $x[] = 3; $y[] = 4; }
function two_nested(&$x, &$y) { $x[] = 7; $y[] = 8; }
function unset_then_append(&$x) { $x[] = 5; unset($x); }
function unset_only(&$x) { unset($x); }
function leak(&$x) { $GLOBALS['leaked'] = &$x; }
function &return_ref(&$x) { $x[] = 6; return $x; }
function &return_property(Box $b) { return $b->a; }
function boom_after_mutate(&$x) { $x[] = 9; throw new RuntimeException('boom'); }
function mutates_then_arg(&$x, $unused) { $x[] = 8; }
function throw_arg() { throw new RuntimeException('arg'); }

function show_result(string $label, callable $fn): void {
    try {
        $fn();
        echo "$label: ok\n";
    } catch (Throwable $e) {
        echo "$label: ", get_class($e), ": ", $e->getMessage(), "\n";
    }
}

$t = new Box;

show_result('static missing', fn() => noop($t->m[0]));
var_dump($t->m);

show_result('static set_bad missing', fn() => set_bad($t->m[0]));
var_dump($t->m);

show_result('static set_good missing', fn() => set_good($t->m[0]));
var_dump($t->m);

$t->m = [[1]];
show_result('static missing partial', fn() => noop($t->m[0][1]));
var_dump($t->m);

$f = 'noop';
$t->m = [];
show_result('dynamic missing', fn() => $f($t->m[0]));
var_dump($t->m);

$f = 'set_bad';
show_result('dynamic set_bad missing', fn() => $f($t->m[0]));
var_dump($t->m);

$f = 'set_good';
$t->m = [];
show_result('dynamic set_good missing', fn() => $f($t->m[0]));
var_dump($t->m);

$t->a = [1, 2];
two($t->a, $t->a);
var_dump($t->a);

$t->m = [[1], [2]];
two_nested($t->m[0], $t->m[0]);
var_dump($t->m);

$t->a = [1, 2];
unset_then_append($t->a);
var_dump($t->a);

$t->a = [1, 2];
unset_only($t->a);
var_dump($t->a);

$t->a = [1, 2];
leak($t->a);
$leaked[0] = 'bad';
var_dump($t->a);
var_dump($leaked);

$t->a = [1, 2];
$r =& return_ref($t->a);
var_dump($t->a);
var_dump($r);
$r[0] = 'bad';
var_dump($t->a);
var_dump($r);

show_result('return property by ref', fn() => return_property($t));

for ($i = 0; $i < 5; $i++) {
    $t->a = [1, 2];
    try { boom_after_mutate($t->a); } catch (RuntimeException $e) {}
}
var_dump($t->a);
sort($t->a);
var_dump($t->a);

$t->m = [];
show_result('exception later argument', fn() => mutates_then_arg($t->m[0], throw_arg()));
var_dump($t->m);
show_result('reuse after argument exception', fn() => set_good($t->m[0]));
var_dump($t->m);

show_result('native type rejection', fn() => set_string($t->native));
var_dump($t->native);

$arrow_ref = fn() => ($local = &$t->a);
show_result('arrow reference rejection', $arrow_ref);
var_dump($t->a);

show_result('array reference rejection', function () use ($t) { return [&$t->a]; });
var_dump($t->a);

show_result('call_user_func_array reference', fn() => call_user_func_array('noop', [&$t->a]));
var_dump($t->a);
--EXPECT--
static missing: TypeError: Cannot assign null to property Box::$m of type int[][] (at [0])
array(0) {
}
static set_bad missing: TypeError: Cannot assign string to property Box::$m of type int[][] (at [0][0])
array(0) {
}
static set_good missing: ok
array(1) {
  [0]=>
  array(1) {
    [0]=>
    int(7)
  }
}
static missing partial: TypeError: Cannot assign null to property Box::$m of type int[][] (at [0][1])
array(1) {
  [0]=>
  array(1) {
    [0]=>
    int(1)
  }
}
dynamic missing: TypeError: Cannot assign null to property Box::$m of type int[][] (at [0])
array(0) {
}
dynamic set_bad missing: TypeError: Cannot assign string to property Box::$m of type int[][] (at [0][0])
array(0) {
}
dynamic set_good missing: ok
array(1) {
  [0]=>
  array(1) {
    [0]=>
    int(7)
  }
}
array(4) {
  [0]=>
  int(1)
  [1]=>
  int(2)
  [2]=>
  int(3)
  [3]=>
  int(4)
}
array(2) {
  [0]=>
  array(3) {
    [0]=>
    int(1)
    [1]=>
    int(7)
    [2]=>
    int(8)
  }
  [1]=>
  array(1) {
    [0]=>
    int(2)
  }
}
array(3) {
  [0]=>
  int(1)
  [1]=>
  int(2)
  [2]=>
  int(5)
}
array(2) {
  [0]=>
  int(1)
  [1]=>
  int(2)
}
array(2) {
  [0]=>
  int(1)
  [1]=>
  int(2)
}
array(2) {
  [0]=>
  string(3) "bad"
  [1]=>
  int(2)
}
array(3) {
  [0]=>
  int(1)
  [1]=>
  int(2)
  [2]=>
  int(6)
}
array(3) {
  [0]=>
  int(1)
  [1]=>
  int(2)
  [2]=>
  int(6)
}
array(3) {
  [0]=>
  int(1)
  [1]=>
  int(2)
  [2]=>
  int(6)
}
array(3) {
  [0]=>
  string(3) "bad"
  [1]=>
  int(2)
  [2]=>
  int(6)
}
return property by ref: TypeError: Cannot create a reference to property Box::$a of type int[]
array(2) {
  [0]=>
  int(1)
  [1]=>
  int(2)
}
array(2) {
  [0]=>
  int(1)
  [1]=>
  int(2)
}
exception later argument: RuntimeException: arg
array(0) {
}
reuse after argument exception: ok
array(1) {
  [0]=>
  array(1) {
    [0]=>
    int(7)
  }
}
native type rejection: TypeError: Cannot assign string to property Box::$native of type int
int(5)
arrow reference rejection: TypeError: Cannot create a reference to property Box::$a of type int[]
array(2) {
  [0]=>
  int(1)
  [1]=>
  int(2)
}
array reference rejection: TypeError: Cannot create a reference to property Box::$a of type int[]
array(2) {
  [0]=>
  int(1)
  [1]=>
  int(2)
}
call_user_func_array reference: TypeError: Cannot create a reference to property Box::$a of type int[]
array(2) {
  [0]=>
  int(1)
  [1]=>
  int(2)
}
