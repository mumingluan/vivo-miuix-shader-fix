"""Host checks of the one-shot refresh policy; Android rendering is not covered."""
from pathlib import Path
import subprocess

root = Path(__file__).resolve().parents[1]
out = root / 'build/host-refresh'
java = Path('C:/Program Files/Java/jdk-21.0.9+10/bin')
sources = {
    'android/os/Looper.java': '''package android.os;
public class Looper {
 public static final Looper main=new Looper();
 public static final Thread owner=Thread.currentThread();
 public static Looper getMainLooper(){return main;}
 public static Looper myLooper(){return Thread.currentThread()==owner?main:null;}
}''',
    'android/app/Activity.java': '''package android.app;
public class Activity {
 public boolean focused=true,finishing,destroyed;
 public int recreations;
 public boolean hasWindowFocus(){return focused;}
 public boolean isFinishing(){return finishing;}
 public boolean isDestroyed(){return destroyed;}
 public void recreate(){recreations++;}
}''',
    'android/app/ActivityThread.java': '''package android.app;
import java.util.*;
public class ActivityThread {
 public static final ActivityThread instance=new ActivityThread();
 public final Map<Object,Object> unrelated=new HashMap<>();
 public final Map<Object,Object> records=new HashMap<>();
 public static ActivityThread currentActivityThread(){return instance;}
 public static final class Record {
  private final Activity target;
  public Record(Activity a){target=a;}
 }
}''',
    'com/axuan/vivomiuix/ShaderRefreshTest.java': '''package com.axuan.vivomiuix;
import android.app.*;
public class ShaderRefreshTest {
 static void check(boolean ok,String message){if(!ok)throw new AssertionError(message);}
 public static void main(String[] args)throws Exception {
  ActivityThread t=ActivityThread.instance;
  check(!ShaderRefresh.refresh(),"empty map");
  t.unrelated.put("provider",new Object());
  Activity a=new Activity();t.records.put("activity",new ActivityThread.Record(a));
  check(ShaderRefresh.refresh()&&a.recreations==1,"focused Activity not recreated");
  a.finishing=true;check(!ShaderRefresh.refresh(),"finishing Activity recreated");a.finishing=false;
  a.destroyed=true;check(!ShaderRefresh.refresh(),"destroyed Activity recreated");a.destroyed=false;
  a.focused=false;check(!ShaderRefresh.refresh(),"background Activity recreated");a.focused=true;
  for(int i=0;i<65;i++)t.records.put(i,new Object());
  check(!ShaderRefresh.refresh(),"oversized map accepted");
  t.records.clear();t.records.put("activity",new ActivityThread.Record(a));
  final Throwable[] result=new Throwable[1];
  Thread worker=new Thread(()->{try{ShaderRefresh.refresh();}catch(Throwable e){result[0]=e;}});
  worker.start();worker.join();
  check(result[0] instanceof IllegalStateException,"worker thread refresh accepted");
  check(a.recreations==1,"refusal changed Activity");
  System.out.println("PASS focused Activity, empty/unrelated/oversized maps, finishing/destroyed/background refusal, main-thread requirement");
 }
}''',
}
files = []
for name, text in sources.items():
    path = out / 'src' / name
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text, encoding='utf-8')
    files.append(str(path))
classes = out / 'classes'
classes.mkdir(parents=True, exist_ok=True)
subprocess.run([str(java/'javac.exe'), '--release', '8', '-Xlint:-options',
                '-d', str(classes), *files, str(root/'src/ShaderRefresh.java')], check=True)
subprocess.run([str(java/'java.exe'), '-Xbootclasspath/a:'+str(classes), '-cp', str(classes),
                'com.axuan.vivomiuix.ShaderRefreshTest'], check=True)
