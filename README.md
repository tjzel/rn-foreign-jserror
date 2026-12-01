# Reproducer: `jsi::JSError` of a second Hermes runtime crashes React Native

The app in `ReproducerApp` has a C++ TurboModule, `NativeForeignError` (`ReproducerApp/shared/NativeForeignError.cpp`). It owns a second Hermes runtime made with `facebook::hermes::makeHermesRuntime()`, which evaluates `throw new Error('thrown on the second runtime')`.

| Variant | What it does | Result on 0.88.1 | Result on 0.88.1 with the `Task::execute` fix |
| --- | --- | --- | --- |
| A | throws on the second runtime in a `jsInvoker_->invokeAsync` callback | `SIGSEGV` in `handleJSError` | no crash, RedBox "Error: thrown on the second runtime" |
| B | throws on the second runtime in a synchronous TurboModule method | `SIGSEGV` in `handleJSError` | not run |
| C | like A, the second runtime is destroyed while the error unwinds | `SIGSEGV` | not run |
| D | like A, the error is rethrown as `jsi::JSError(rnRuntime, message)` | no crash, RedBox | not run |
| E | like B, with the same conversion | no crash, JS catches it | not run |
| F | like B, called at module scope of `index.js` while the bundle evaluates | no crash, RedBox "[runtime not ready]: Error: Error" (message lost), app not registered | same as 0.88.1 |
| G | a `BindingsInstaller` throws on the second runtime in the `initializeRuntime` task, before the bundle evaluates | no crash, RedBox "[runtime not ready]: Error: thrown on the second runtime" | same output; by the code, `Task::execute` now hands the error handler an `Error` of the React Native runtime, which the output does not show |
| Baseline | `setTimeout(() => { throw new Error() })` | no crash, RedBox | not run |

F and G run before `JsErrorHandler` marks the runtime ready, so React Native reports them with its C++ error pipeline (`handleErrorWithCppPipeline`) instead of calling `ErrorUtils` in JS. That pipeline still reads properties of `error.value()` on the React Native runtime. In 4 runs of F and 4 of G per build on one phone (POCO X3 Pro, Android 11) it did not crash.

Android passes no `beforeLoad` callback to `ReactInstance::loadScript`, so an app has no hook that runs native code in the bundle-loading task itself. G uses the `bindingsInstaller` of `getDefaultReactHost`, which runs in the `initializeRuntime` task that the same `RuntimeScheduler` runs just before it. The prebuilt `react-android` does not ship `JBindingsInstaller.h`, so `ForeignErrorBindingsInstaller.h` declares a class with the same layout.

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

F and G run during startup. Start them with a cold start:

```sh
adb shell am start -S -n com.reproducerapp/.MainActivity -a android.intent.action.VIEW -d repro://startup/F
adb shell am start -S -n com.reproducerapp/.MainActivity -a android.intent.action.VIEW -d repro://startup/G
```

`MainActivity` passes the variant to native code before React Native starts. Any other launch runs neither.

### With the fix

`patches/react-native-task-execute-foreign-jserror.patch` is the `Task::execute` change of react/react-native#60440. Apply it to `node_modules/react-native` and build React Native Android from source with the `reactNativeFromSource` property, which `android/settings.gradle` turns into an `includeBuild` of `node_modules/react-native`:

```sh
cd ReproducerApp
patch -p1 -d node_modules/react-native < ../patches/react-native-task-execute-foreign-jserror.patch
tar xzf node_modules/react-native/sdks/download/hermes.tar.gz --strip-components=1 -C node_modules/react-native/sdks/hermes
cd android
./gradlew assembleDebug -PreactNativeArchitectures=arm64-v8a -PreactNativeFromSource=true
```

The `tar` step is needed once, after the first build downloads the Hermes sources and fails: the `unzipHermes` task strips only a `facebook-hermes-` top-level folder, and the tarball now has `meta-hermes-<sha>`. The app keeps the prebuilt `hermes-android` at runtime. `react-native.config.js` turns off Android autolinking of the unused `react-native-safe-area-context`, because its `com.facebook.react:react-native:+` dependency would pull the prebuilt `react-android` next to the source build.

## Run on iOS

```sh
cd ReproducerApp
yarn
cd ios && bundle install && bundle exec pod install && cd ..
yarn ios
```

Then tap a button.
