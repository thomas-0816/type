--TEST--
Type: intersections
--EXTENSIONS--
type
--FILE--
<?php

namespace App {
    use Type;

    interface I1 {}
    interface I2 {}
    class BothI implements I1, I2 {}
    class OnlyI1 implements I1 {}

    class AppIntersectionProp {
        #[Type('\App\I1 & \App\I2')]
        public $v;
    }
}

namespace {
    interface Alpha {}
    interface Beta {}

    class AlphaOnly implements Alpha {}
    class BetaOnly implements Beta {}
    class BothAlphaBeta implements Alpha, Beta {}

    class BaseAlpha implements Alpha {}
    class BothSub extends BaseAlpha implements Beta {}
    class BaseAlphaOnly extends BaseAlpha {}

    class IntersectionProp {
        #[Type('Alpha & Beta')]
        public $v;
    }

    class ClassAndInterfaceProp {
        #[Type('BaseAlpha & Beta')]
        public $v;
    }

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

    $basic = new IntersectionProp;
    expect_valid($basic, 'Alpha&Beta accepts BothAlphaBeta', new BothAlphaBeta);
    expect_invalid($basic, 'Alpha&Beta rejects AlphaOnly', new AlphaOnly);
    expect_invalid($basic, 'Alpha&Beta rejects BetaOnly', new BetaOnly);
    expect_invalid($basic, 'Alpha&Beta rejects stdClass', new stdClass);
    expect_invalid($basic, 'Alpha&Beta rejects array', []);
    expect_invalid($basic, 'Alpha&Beta rejects null', null);

    $classInterface = new ClassAndInterfaceProp;
    expect_valid($classInterface, 'BaseAlpha&Beta accepts BothSub', new BothSub);
    expect_invalid($classInterface, 'BaseAlpha&Beta rejects BaseAlphaOnly', new BaseAlphaOnly);
    expect_invalid($classInterface, 'BaseAlpha&Beta rejects AlphaOnly', new AlphaOnly);
    expect_invalid($classInterface, 'BaseAlpha&Beta rejects stdClass', new stdClass);

    $app = new \App\AppIntersectionProp;
    expect_valid($app, '\App\I1&\App\I2 accepts BothI', new \App\BothI);
    expect_invalid($app, '\App\I1&\App\I2 rejects OnlyI1', new \App\OnlyI1);
    expect_invalid($app, '\App\I1&\App\I2 rejects stdClass', new stdClass);
}

?>
--EXPECT--
valid ok: Alpha&Beta accepts BothAlphaBeta
invalid ok: Alpha&Beta rejects AlphaOnly
invalid ok: Alpha&Beta rejects BetaOnly
invalid ok: Alpha&Beta rejects stdClass
invalid ok: Alpha&Beta rejects array
invalid ok: Alpha&Beta rejects null
valid ok: BaseAlpha&Beta accepts BothSub
invalid ok: BaseAlpha&Beta rejects BaseAlphaOnly
invalid ok: BaseAlpha&Beta rejects AlphaOnly
invalid ok: BaseAlpha&Beta rejects stdClass
valid ok: \App\I1&\App\I2 accepts BothI
invalid ok: \App\I1&\App\I2 rejects OnlyI1
invalid ok: \App\I1&\App\I2 rejects stdClass
