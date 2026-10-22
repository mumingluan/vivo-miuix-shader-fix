#!/system/bin/sh
echo "=== vivo Miuix Shader Fix ==="
echo "Published repair library:"
sha256sum /data/adb/vivo-miuix-shader-fix/payload.so 2>/dev/null
echo "Recent loader and repair status:"
logcat -d -s VivoMiuixLoader:I VivoMiuixShaderFix:I '*:S' | tail -30
echo "After the loader's first activation, end and reopen the manager to load a repair-library update."
