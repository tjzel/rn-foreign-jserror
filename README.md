# Reproducer: `jsi::JSError` of a second Hermes runtime crashes React Native

The app in `ReproducerApp` has a C++ TurboModule, `NativeForeignError` (`ReproducerApp/shared/NativeForeignError.cpp`). It owns a second Hermes runtime made with `facebook::hermes::makeHermesRuntime()`, which evaluates `throw new Error('thrown on the second runtime')`.

| Variant | What it does | Result on 0.88.1 |
| --- | --- | --- |
| A | throws on the second runtime in a `jsInvoker_->invokeAsync` callback | `SIGSEGV` in `handleJSError` |
| B | throws on the second runtime in a synchronous TurboModule method | `SIGSEGV` in `handleJSError` |
| C | like A, the second runtime is destroyed while the error unwinds | `SIGSEGV` |
| D | like A, the error is rethrown as `jsi::JSError(rnRuntime, message)` | no crash, RedBox |
| E | like B, with the same conversion | no crash, JS catches it |
| Baseline | `setTimeout(() => { throw new Error() })` | no crash, RedBox |

## Run on Android

```sh
cd ReproducerApp
yarn
cd android
./gradlew assembleDebug -PreactNativeArchitectures=arm64-v8a
adb install -r app/build/outputs/apk/debug/app-debug.apk
adb shell am start -S -n com.reproducerapp/.MainActivity -a android.intent.action.VIEW -d repro://run/A
```

The debug build embeds the JS bundle (`debuggableVariants = []`), so Metro is not needed. Replace `A` with another variant name, or tap its button.

## Run on iOS

```sh
cd ReproducerApp
yarn
cd ios && bundle install && bundle exec pod install && cd ..
yarn ios
```

Then tap a button.
