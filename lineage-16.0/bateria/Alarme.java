import android.app.AlarmManager; import android.content.Context; import android.os.*;
// Marca alarmes silenciosos do Android (RTC_WAKEUP, exatos). Argumentos: segundos a partir de agora.
public class Alarme {
  public static void main(String[] a) throws Exception {
    android.system.Os.setgid(1000); android.system.Os.setuid(1000); // usuario do sistema, como o servico de alarmes espera
    Looper.prepareMainLooper();
    Class<?> c = Class.forName("android.app.ActivityThread");
    Object t = c.getMethod("systemMain").invoke(null);
    Context x = (Context) c.getMethod("getSystemContext").invoke(t);
    AlarmManager m = (AlarmManager) x.getSystemService("alarm");
    final int n = a.length; final int[] f = {0}; long z = System.currentTimeMillis();
    for (int i = 0; i < n; i++) {
      final long q = z + Long.parseLong(a[i]) * 1000; final int k = i + 1;
      m.setExact(AlarmManager.RTC_WAKEUP, q, "t285-alarme-" + k, new AlarmManager.OnAlarmListener() { public void onAlarm() {
        long d = System.currentTimeMillis() - q;
        System.out.println("alarme " + k + " de " + n + ": " + new java.util.Date() + ", atraso " + d + " ms"); System.out.flush();
        SystemClock.sleep(2500); if (++f[0] == n) System.exit(0); } }, new Handler());
      System.out.println("marcado " + k + ": " + new java.util.Date(q));
    }
    System.out.flush(); Looper.loop();
  }
}
