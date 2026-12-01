# Reproducer: `jsi::JSError` of a second Hermes runtime crashes React Native

The app in `ReproducerApp` has a C++ TurboModule, `NativeForeignError` (`ReproducerApp/shared/NativeForeignError.cpp`). It owns a second Hermes runtime made with `facebook::hermes::makeHermesRuntime()`, which evaluates `throw new Error('thrown on the second runtime')`.

| Variant | What it does | Result on 0.88.1 | Result on 0.88.1 with the `Task::execute` fix |
| --- | --- | --- | --- |
| A | throws on the second runtime in a `jsInvoker_->invokeAsync` callback | `SIGSEGV` in `handleJSError` | no crash, RedBox "Error: thrown on the second runtime" |
| B | throws on the second runtime in a synchronous TurboModule method | `SIGSEGV` in `handleJSError` | not run |
| C | like A, the second runtime is destroyed while the error unwinds | `SIGSEGV` | not run |
| D | like A, the error is rethrown as `jsi::JSError(rnRuntime, message)` | no crash, RedBox | not run |
| E | like B, with the same conversion | no crash, JS catches it | not run |
| F | like B, called at module scope of `index.js` while the bundle evaluates | no crash, RedBox "[runtime not ready]: Error: Error" (message lost) | same |
| F2 | like F, the second runtime is destroyed while the error unwinds | `SIGSEGV` (`SEGV_MAPERR`) during bundle evaluation | same |
| F3 | like F, and the React Native runtime collects garbage while it reports the error | `SIGSEGV` (`SEGV_ACCERR`) in the GC | same |
| G | a `BindingsInstaller` throws on the second runtime in the `initializeRuntime` task, before the bundle evaluates | no crash, RedBox "[runtime not ready]: Error: thrown on the second runtime" | same output; by the code, `Task::execute` now hands the error handler an `Error` of the React Native runtime |
| H | a host function installed as `global.__throwForeign` with `jsi::Function::createFromHostFunction` throws on the second runtime; module scope of `index.js` calls it | no crash, RedBox "[runtime not ready]: Error: Error" (message lost) | same |
| H2 | like H, the second runtime is destroyed while the error unwinds | `SIGSEGV` (`SEGV_MAPERR`) during bundle evaluation | same |
| H3 | like H, plus the garbage collection of F3 | `SIGSEGV` (`SEGV_ACCERR`) in the GC | same |
| I | like H, called after startup from a `setTimeout` callback | `SIGSEGV` (`SEGV_ACCERR`), like A | no crash, RedBox "Error: , stack: global@1:15" (message lost) |
| I2 | like I, the second runtime is destroyed while the error unwinds | `SIGSEGV` (`SEGV_MAPERR`) | same |
| Baseline | `setTimeout(() => { throw new Error() })` | no crash, RedBox | not run |

F to I2 ran 3 times per build on one phone (POCO X3 Pro, Android 11). F, G and H run before `JsErrorHandler` marks the runtime ready, so React Native reports them with its C++ error pipeline (`handleErrorWithCppPipeline`) instead of calling `ErrorUtils` in JS.

F and H do not crash only because nothing decodes the corrupted value before React Native tears the instance down. Hermes on Android uses compressed pointers in a contiguous heap per runtime. A host function that lets the foreign `jsi::JSError` escape puts the raw pointer of the other runtime's object into the React Native runtime (`HFContext::func` in `API/hermes/hermes.cpp`). Reading its properties decodes its compressed fields against the React Native heap, which returns wrong but readable data, so the message is lost. Storing it in a heap cell, which Metro's `module.error = e` does, encodes an offset that decodes into the uncommitted part of the React Native heap. The first GC that traces it crashes (F3, H3), and so does `ErrorUtils` when it reads the stored error (A, I). Native code logs each foreign throw with the tag `ForeignErrorRepro`: the runtimes, the error object address, and where its fields and its stored form decode in the React Native heap (`shared/ForeignErrorLog.cpp`).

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

F, F2, F3, G, H, H2 and H3 run during startup. Start them with a cold start:

```sh
adb shell am start -S -n com.reproducerapp/.MainActivity -a android.intent.action.VIEW -d repro://startup/F
adb shell am start -S -n com.reproducerapp/.MainActivity -a android.intent.action.VIEW -d repro://startup/H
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
