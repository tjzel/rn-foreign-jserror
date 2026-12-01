import type { TurboModule } from 'react-native';
import { TurboModuleRegistry } from 'react-native';

export interface Spec extends TurboModule {
  throwFromSecondRuntimeInScheduledTask(): void;
  throwFromSecondRuntimeInMethod(): void;
  throwFromDestroyedRuntimeInScheduledTask(): void;
  throwFromDestroyedRuntimeInMethod(): void;
  throwConvertedInScheduledTask(): void;
  throwConvertedInMethod(): void;
  installGlobalThrower(destroyRuntime: boolean, variant: string): void;
  collectGarbage(): void;
  log(message: string): void;
  getStartupVariant(): string;
}

export default TurboModuleRegistry.getEnforcing<Spec>('NativeForeignError');
