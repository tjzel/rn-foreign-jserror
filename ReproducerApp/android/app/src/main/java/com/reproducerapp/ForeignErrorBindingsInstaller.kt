package com.reproducerapp

import com.facebook.jni.HybridData
import com.facebook.jni.annotations.DoNotStrip
import com.facebook.react.runtime.BindingsInstaller
import com.facebook.soloader.SoLoader

class ForeignErrorBindingsInstaller : BindingsInstaller(initHybrid()) {

  companion object {
    init {
      SoLoader.loadLibrary("appmodules")
    }

    @JvmStatic @DoNotStrip private external fun initHybrid(): HybridData

    @JvmStatic @DoNotStrip external fun setStartupVariant(variant: String)
  }
}
