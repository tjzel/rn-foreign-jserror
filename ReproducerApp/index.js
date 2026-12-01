/**
 * @format
 */

import { AppRegistry } from 'react-native';
import App from './App';
import { name as appName } from './app.json';
import NativeForeignError from './specs/NativeForeignError';

if (NativeForeignError.getStartupVariant() === 'F') {
  console.log('running variant F during bundle evaluation');
  NativeForeignError.throwFromSecondRuntimeInMethod();
}

AppRegistry.registerComponent(appName, () => App);
