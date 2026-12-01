import type { TurboModule } from 'react-native';
import { TurboModuleRegistry } from 'react-native';

export interface Spec extends TurboModule {
  throwFromSecondRuntimeInScheduledTask(): void;
  throwFromSecondRuntimeInMethod(): void;
  throwFromDestroyedRuntimeInScheduledTask(): void;
  throwConvertedInScheduledTask(): void;
  throwConvertedInMethod(): void;
  getStartupVariant(): string;
}

export default TurboModuleRegistry.getEnforcing<Spec>('NativeForeignError');
