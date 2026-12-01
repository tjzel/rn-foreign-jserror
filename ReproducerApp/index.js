/**
 * @format
 */

import { AppRegistry } from 'react-native';
import App from './App';
import { name as appName } from './app.json';
import NativeForeignError from './specs/NativeForeignError';

const startupVariant = NativeForeignError.getStartupVariant();
const log = message => NativeForeignError.log(message);

function collectGarbageWhileReportingTheError() {
  global.__getBundleMetadata = () => {
    log(startupVariant + ': __getBundleMetadata called by the error handler');
    NativeForeignError.collectGarbage();
    return null;
  };
}

if (startupVariant === 'F' || startupVariant === 'F3') {
  if (startupVariant === 'F3') {
    collectGarbageWhileReportingTheError();
  }
  log(startupVariant + ': calling throwFromSecondRuntimeInMethod() at module scope');
  NativeForeignError.throwFromSecondRuntimeInMethod();
  log(startupVariant + ': throwFromSecondRuntimeInMethod() returned');
} else if (startupVariant === 'F2') {
  log('F2: calling throwFromDestroyedRuntimeInMethod() at module scope');
  NativeForeignError.throwFromDestroyedRuntimeInMethod();
  log('F2: throwFromDestroyedRuntimeInMethod() returned');
} else if (
  startupVariant === 'H' ||
  startupVariant === 'H2' ||
  startupVariant === 'H3'
) {
  if (startupVariant === 'H3') {
    collectGarbageWhileReportingTheError();
  }
  NativeForeignError.installGlobalThrower(
    startupVariant === 'H2',
    startupVariant,
  );
  log(startupVariant + ': calling global.__throwForeign() at module scope');
  global.__throwForeign();
  log(startupVariant + ': global.__throwForeign() returned');
}

AppRegistry.registerComponent(appName, () => App);
