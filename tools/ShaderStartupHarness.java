package com.axuan.vivomiuix;

import android.graphics.RuntimeShader;
import android.graphics.LinearGradient;
import android.graphics.Shader;
import android.system.Os;
import java.lang.reflect.Method;

/** Uninstrumented app_process control: no Frida and no real app UI. */
public final class ShaderStartupHarness {
    private static native boolean initialize(String library);
    public static void main(String[] args) throws Exception {
        System.load(args[0]);
        Os.setuid(2000);
        Method copy = null;
        for (Method m : Shader.class.getDeclaredMethods()) {
            if (m.getReturnType() == Shader.class && m.getParameterTypes().length == 1 && m.getParameterTypes()[0] == boolean.class) {
                if (copy != null) throw new AssertionError("Ambiguous Shader contract");
                copy = m;
            }
        }
        if (copy == null) throw new AssertionError("No Shader contract");
        copy.setAccessible(true);
        LinearGradient gradient = new LinearGradient(0,0,1,1,0xffff0000,0xff00ff00,Shader.TileMode.CLAMP);
        Object[] before = {copy.invoke(gradient, false), copy.invoke(gradient, true)};
        boolean installed = initialize(args[1]);
        System.out.println("installed=" + installed);
        if (!installed) System.exit(2);
        RuntimeShader runtime = new RuntimeShader("half4 main(float2 p){return half4(1,0,0,1);}");
        if (copy.invoke(runtime, false) != runtime) throw new AssertionError("RuntimeShader not preserved");
        for (int i = 0; i < 2; i++) {
            Object after = copy.invoke(gradient, i != 0);
            if ((before[i] == null) != (after == null) ||
                (before[i] != null && before[i].getClass() != after.getClass()) ||
                (before[i] == gradient) != (after == gradient))
                throw new AssertionError("Ordinary shader behavior changed, argument=" + (i != 0));
        }
        System.out.println("PASS RuntimeShader identity and unchanged LinearGradient behavior");
    }
}
