import { useEffect } from 'react';
import { Button, Linking, View, StyleSheet, Text } from 'react-native';
import NativeForeignError from './specs/NativeForeignError';

const log = (message: string) => NativeForeignError.log(message);

function callGlobalThrower(destroyRuntime: boolean, variant: string) {
  NativeForeignError.installGlobalThrower(destroyRuntime, variant);
  log(variant + ': calling global.__throwForeign()');
  (globalThis as unknown as { __throwForeign: () => void }).__throwForeign();
  log(variant + ': global.__throwForeign() returned');
}

const variants: Record<string, () => void> = {
  A: () => {
    log('A: calling throwFromSecondRuntimeInScheduledTask()');
    NativeForeignError.throwFromSecondRuntimeInScheduledTask();
  },
  B: () => {
    log('B: calling throwFromSecondRuntimeInMethod()');
    NativeForeignError.throwFromSecondRuntimeInMethod();
    log('B: throwFromSecondRuntimeInMethod() returned');
  },
  C: () => {
    log('C: calling throwFromDestroyedRuntimeInScheduledTask()');
    NativeForeignError.throwFromDestroyedRuntimeInScheduledTask();
  },
  D: () => {
    log('D: calling throwConvertedInScheduledTask()');
    NativeForeignError.throwConvertedInScheduledTask();
  },
  E: () => {
    log('E: calling throwConvertedInMethod()');
    try {
      NativeForeignError.throwConvertedInMethod();
    } catch (e) {
      log('E: caught in JS: ' + String(e));
    }
  },
  I: () => callGlobalThrower(false, 'I'),
  I2: () => callGlobalThrower(true, 'I2'),
  Baseline: () => {
    log('Baseline: scheduling a throw on the React Native runtime');
    setTimeout(() => {
      throw new Error('thrown on the React Native runtime');
    }, 0);
  },
};

function App() {
  useEffect(() => {
    Linking.getInitialURL().then(url => {
      const variant = url?.split('/').pop();
      if (variant && variants[variant]) {
        console.log('running variant ' + variant);
        setTimeout(variants[variant], 1000);
      }
    });
  }, []);

  return (
    <View style={styles.container}>
      <Text style={styles.title}>jsi::JSError from a second Hermes runtime</Text>
      <Button
        title="A: throw in a task scheduled with CallInvoker"
        onPress={variants.A}
      />
      <Button
        title="B: throw in a TurboModule method"
        onPress={variants.B}
      />
      <Button
        title="C: throw in a task scheduled with CallInvoker, runtime destroyed during unwinding"
        onPress={variants.C}
      />
      <Button
        title="D: like A, error converted to the React Native runtime"
        onPress={variants.D}
      />
      <Button
        title="E: like B, error converted to the React Native runtime"
        onPress={variants.E}
      />
      <Button
        title="I: throw in a host function installed on global"
        onPress={variants.I}
      />
      <Button
        title="I2: like I, the second runtime is destroyed during unwinding"
        onPress={variants.I2}
      />
      <Button
        title="Baseline: throw on the React Native runtime"
        onPress={variants.Baseline}
      />
    </View>
  );
}

const styles = StyleSheet.create({
  container: { flex: 1, justifyContent: 'center', gap: 16, padding: 16 },
  title: { fontSize: 18, fontWeight: '600', textAlign: 'center' },
});

export default App;
