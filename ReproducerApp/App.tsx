import { useEffect } from 'react';
import { Button, Linking, View, StyleSheet, Text } from 'react-native';
import NativeForeignError from './specs/NativeForeignError';

const variants: Record<string, () => void> = {
  A: () => NativeForeignError.throwFromSecondRuntimeInScheduledTask(),
  B: () => NativeForeignError.throwFromSecondRuntimeInMethod(),
  C: () => NativeForeignError.throwFromDestroyedRuntimeInScheduledTask(),
  D: () => NativeForeignError.throwConvertedInScheduledTask(),
  E: () => {
    try {
      NativeForeignError.throwConvertedInMethod();
    } catch (e) {
      console.log('caught in JS: ' + String(e));
    }
  },
  Baseline: () => {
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
