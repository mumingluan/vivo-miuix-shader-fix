package com.axuan.vivomiuix;

import java.lang.reflect.Field;
import java.lang.reflect.Method;
import java.lang.reflect.Modifier;
import java.util.Map;

/** Discard the first composition if it was drawn before the shader hook. */
public final class ShaderRefresh {
    private ShaderRefresh() { }
    public static boolean refresh() throws Exception {
        Class<?> threadClass = Class.forName("android.app.ActivityThread", false, null);
        Class<?> activityClass = Class.forName("android.app.Activity", false, null);
        Object thread = threadClass.getMethod("currentActivityThread").invoke(null);
        if (thread == null) return false;
        Method focused = activityClass.getMethod("hasWindowFocus");
        Method finishing = activityClass.getMethod("isFinishing");
        Method destroyed = activityClass.getMethod("isDestroyed");
        Class<?> looperClass = Class.forName("android.os.Looper", false, null);
        Object main = looperClass.getMethod("getMainLooper").invoke(null);
        if (main == null || main != looperClass.getMethod("myLooper").invoke(null))
            throw new IllegalStateException("Shader refresh must run on the main queue");
        Method recreate = activityClass.getMethod("recreate");
        for (Field mapField : threadClass.getDeclaredFields()) {
            if (Modifier.isStatic(mapField.getModifiers()) || !Map.class.isAssignableFrom(mapField.getType())) continue;
            mapField.setAccessible(true);
            Object value = mapField.get(thread);
            if (!(value instanceof Map) || ((Map<?,?>) value).size() > 64) continue;
            for (Object record : ((Map<?,?>) value).values().toArray()) {
                if (record == null) continue;
                for (Field field : record.getClass().getDeclaredFields()) {
                    if (Modifier.isStatic(field.getModifiers()) || !activityClass.isAssignableFrom(field.getType())) continue;
                    field.setAccessible(true);
                    final Object activity = field.get(record);
                    if (activity == null || Boolean.TRUE.equals(finishing.invoke(activity)) ||
                        Boolean.TRUE.equals(destroyed.invoke(activity)) || !Boolean.TRUE.equals(focused.invoke(activity))) continue;
                    recreate.invoke(activity);
                    return true;
                }
            }
        }
        return false;
    }
}
