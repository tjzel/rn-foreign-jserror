Pod::Spec.new do |s|
  s.name         = 'NativeForeignError'
  s.version      = '0.0.1'
  s.summary      = 'C++ TurboModule that throws a JS error on a second Hermes runtime.'
  s.homepage     = 'https://github.com/react-native-community/reproducer-react-native'
  s.license      = 'MIT'
  s.author       = 'reproducer'
  s.platforms    = { :ios => min_ios_version_supported }
  s.source       = { :path => '.' }
  s.source_files = '*.{h,cpp,mm}'
  s.dependency 'hermes-engine'
  install_modules_dependencies(s)
end
