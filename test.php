<?php

// Usage: php -d extension=modules/type.so test.php

require __DIR__ . '/type.stub.php';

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


#[Param(foo: 'int[] | string[]')]
#[Param(baz: 'float[]')]
#[Returns('string[] | Test[]')]
function testArray(array $foo, string $bar, array $baz): array {
    //var_dump($foo);
    return ['asd'];
}


$foo = [1, 2];
$baz = [1.12];
for ($i = 0; $i < 1000; $i++) {
    testArray($foo, '', $baz);
}
$foo = [1, 2, 3];
$baz = [1.12];
for ($i = 0; $i < 1000; $i++) {
    testArray($foo, '', $baz);
}

$ref = 42;
$test = new Test();
$test->foo = [1,1,2, 1, $ref];
sort($test->foo);
$test->baz = [1.1];
var_dump($test);


class Test2 {
    #[Type('int[] | string[]')]
    public static array $foo;

    #[Type('float[]')]
    public static array $baz;

    #[Param(foo: 'int[] | string[]')]
    #[Param(baz: 'float[]')]
    #[Returns('string[]')]
    public static function testArray(array $foo, string $bar, array $baz): array {
        return [];
    }
}

$ref = 42;
$test = new Test2();
$test::$foo = [1,1,2, 1, $ref];
sort($test::$foo);
$test::$baz = [1.1];
var_dump($test::$foo);
