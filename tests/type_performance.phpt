--TEST--
Type: performance comparison with and without Type/Param/Returns attributes
--EXTENSIONS--
type
--FILE--
<?php

class Test {
    #[Type('int[] | string[]')]
    public array $foo;

    #[Type('float[]')]
    public array $baz;

    #[Param(foo: 'int[] | string[]')]
    #[Param(baz: 'float[]')]
    #[Returns('string[]')]
    public function testArray(array $foo, string $bar, array $baz): array {
        return [];
    }
}

class PlainTest {
    public array $foo;
    public array $baz;

    public function testArray(array $foo, string $bar, array $baz): array {
        return [];
    }
}

function benchmark(callable $work, int $iterations): int
{
    $work();
    $best = PHP_INT_MAX;
    for ($round = 0; $round < 3; $round++) {
        $start = hrtime(true);
        for ($i = 0; $i < $iterations; $i++) {
            $work();
        }
        $best = min($best, hrtime(true) - $start);
    }
    return $best;
}

$foo = [1, 2, 3, 4, 5];
$baz = [1.0, 2.0, 3.0, 4.0, 5.0];
$iterations = 1000;

$typed = new Test;
$plain = new PlainTest;

$typed->foo = $foo;
$typed->baz = $baz;
$plain->foo = $foo;
$plain->baz = $baz;

$typedProps = benchmark(function () use ($typed, $foo, $baz): void {
    $typed->foo = $foo;
    $typed->baz = $baz;
}, $iterations);
$plainProps = benchmark(function () use ($plain, $foo, $baz): void {
    $plain->foo = $foo;
    $plain->baz = $baz;
}, $iterations);

$typedCall = benchmark(function () use ($typed, $foo, $baz): void {
    $typed->testArray($foo, 'bar', $baz);
}, $iterations);
$plainCall = benchmark(function () use ($plain, $foo, $baz): void {
    $plain->testArray($foo, 'bar', $baz);
}, $iterations);

// Keep the threshold generous to avoid CI noise while still catching
// pathological regressions from repeated parsing or uncached lookups.
$maxRatio = 50;
echo 'property writes: ', ($typedProps <= $plainProps * $maxRatio ? 'ok' : 'too slow'), "\n";
echo 'method calls: ', ($typedCall <= $plainCall * $maxRatio ? 'ok' : 'too slow'), "\n";

try {
    $typed->foo = [1.5];
    echo "typed validation: bad\n";
} catch (TypeError $e) {
    echo "typed validation: ok\n";
}

$plain->foo = [1.5];
echo 'plain validation: ', ($plain->foo === [1.5] ? 'ok' : 'bad'), "\n";

?>
--EXPECT--
property writes: ok
method calls: ok
typed validation: ok
plain validation: ok
