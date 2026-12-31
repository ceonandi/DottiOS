package com.ceonandi.dottios;
import java.awt.image.BufferedImage; import java.io.*; import java.nio.charset.StandardCharsets; import java.nio.file.*; import java.util.*; import javax.imageio.ImageIO;
/** Runs the app's native half on a computer, against a made-up phone folder. */
final class Core {
  static { System.load(new File("build/apptest/libdottios.so").getAbsolutePath()); }
  static native void start(byte[] f, byte[] c, byte[] n, int w, int h, int caps, int seed); static native int frame(int ms, int local); static native int idle(int u); static native int present(); static native void surface(Object s); static native void resize(int w, int h); static native void touch(int t, float x, float y); static native void key(int k); static native void button(int k); static native void battery(float l, int c); static native void caps(int c); static native void flush();
  static native void pic(int n, int s, int[] p); static native void done(int n, int ok, long len); static native void say(int k, int n); static native void media(int s, int p, int d); static native void tag(byte[] t, byte[] a); static native void root(int v, byte[] p); static native void gone(int v); static native int gen(); static native void scanning(int on); static native long look(byte[] p, int first); static native int merge(int v, long s, int g, int last); static native void mic(short[] a, int n); static native void picked(int k, int w, int h, byte[] d, byte[] n); static native void shot(int[] a);
  static final int BASE = 1|2|4|8|2048|32768|131072|262144, W = 720, H = 1604; static int t = 0; static final ArrayDeque<Runnable> later = new ArrayDeque<>(); static final List<String> ops = new ArrayList<>(); static byte[] b(String s) { return s.getBytes(StandardCharsets.UTF_8); }
  static void op(int op, int a, int c, byte[] s) { String x = new String(s, StandardCharsets.UTF_8); if (op != 4 && op != 100) ops.add(op + ":" + a + ":" + c + ":" + x); if (op == 4) later.add(() -> pic(a, c, decodeNow(s, c, W * 1700))); if (op == 3) later.add(() -> { String[] q = x.split("\n"); boolean ok = false; try { Files.copy(Path.of(q[0]), Path.of(q[1])); ok = true; } catch (IOException e) { System.out.println("copy failed " + e); } done(c, ok ? 1 : 0, new File(q[1]).length()); }); }
  static int[] decodeNow(byte[] p, int slot, int max) { try { BufferedImage i = ImageIO.read(new File(new String(p, StandardCharsets.UTF_8))); if (i == null) return null; int w = i.getWidth(), h = i.getHeight(), q = Math.min(w, h); double k = Math.min(1, Math.sqrt((double) max / w / h)); int tw = slot == 4 ? 208 : (int) (w * k), th = slot == 4 ? 208 : (int) (h * k); int[] o = new int[tw * th + 2]; o[0] = tw; o[1] = th; for (int y = 0; y < th; y++) for (int x = 0; x < tw; x++) o[2 + y * tw + x] = (slot == 4 ? i.getRGB((w - q) / 2 + x * q / tw, (h - q) / 2 + y * q / th) : i.getRGB(x * w / tw, y * h / th)) & 0xffffff; return o; } catch (Exception e) { return null; } }
  static void run(int ms) { for (int e = t + ms; t < e; ) { t += 16; while (!later.isEmpty()) later.poll().run(); if (frame(t, 1799000000 + t / 1000) != 0) present(); } }
  static void tap(double x, double y) { touch(0, (float) x * 2, (float) y * 2); run(48); touch(2, (float) x * 2, (float) y * 2); run(450); }
  static void drag(double x, double y, double z, double q) { touch(0, (float) x * 2, (float) y * 2); run(16); for (int i = 1; i <= 8; i++) { touch(1, (float) (x + (z - x) * i / 8) * 2, (float) (y + (q - y) * i / 8) * 2); run(16); } touch(2, (float) z * 2, (float) q * 2); run(750); }
  static void type(String s) { s.codePoints().forEach(c -> { key(c); run(16); }); }
  static void open(String s) { drag(180, 300, 180, 520); type(s); run(200); key('\n'); run(900); } static void home() { drag(180, H / 2 - 5, 180, 300); run(400); } static int n;
  static void pict(String nm) throws Exception { int[] a = new int[W * H]; shot(a); BufferedImage i = new BufferedImage(W, H, BufferedImage.TYPE_INT_RGB); for (int k = 0; k < a.length; k++) i.setRGB(k % W, k / W, (a[k] & 255) << 16 | a[k] & 0xff00 | a[k] >> 16 & 255); ImageIO.write(i, "png", new File("shots/" + nm + ".png")); }
  static int scan(String p) { int g = gen(); long f = look(b(p), 0); int r = merge(4, f, g, 1); run(700); return r; }
  static void must(boolean ok, String what) { System.out.println((ok ? "ok   " : "FAIL ") + what); if (!ok) n++; }
  static boolean is(String p) { return new File(p).exists(); }
  public static void main(String[] v) throws Exception {
    String R = v[0], D = v[1]; boolean again = v.length > 2; int hh = H / 2, YES = hh - 70; new File(D).mkdirs(); surface("x"); start(b(D), b(D), b("Android test"), W, H, BASE | 524288, 7); surface("x");
    if (!again) { run(3000); tap(180, hh - 128); run(1200); for (int i = 0; i < 4; i++) { tap(180, hh - 52); run(500); } tap(180, hh - 290); run(1000); tap(180, hh - 44); run(1000); tap(180, hh - 33); run(1000); tap(180, hh - 74); run(1300); pict("a_ask"); tap(180, hh - 104); run(500); must(ops.contains("23:0:0:"), "Allow access opens Android's page"); open("files"); pict("a_no"); home(); open("pics"); pict("a_nopics"); home(); }
    else { run(3000); drag(180, 600, 180, 250); run(900); }
    caps(BASE); root(4, b(R)); scanning(1); must(scan(R) == 1, "list taken over"); scanning(0); run(600);
    if (again) { open("files"); pict("b_files"); home(); open("pics"); tap(300, 131); run(900); pict("b_fav"); home(); open("files"); tap(60 + 240, 118 + 102 + 102 + 40 + 88); run(700); pict("b_bin"); tap(150, 134 + 6 + 29); run(300); tap(95, hh - 54); run(800); pict("b_back"); must(is(R + "/Download/holiday.txt") && !is(R + "/DottiOS/Trash/holiday.txt"), "restored to Download after a restart");
      home(); byte[] bk = Files.readAllBytes(Path.of(v[2])); picked(3, 0, 0, bk, b("DottiOS-backup")); run(2500); open("notes"); pict("b_notes"); home(); open("pics"); run(900); pict("b_pics"); must(is(R + "/DCIM/Camera/20261230_000000.jpg"), "photos untouched by a backup"); flush(); System.exit(n > 0 ? 1 : 0); }
    open("pics"); run(1500); pict("a_pics"); tap(180, 131); run(1200); pict("a_albums"); tap(97, 240); run(900); pict("a_album"); tap(72, 190); run(900); pict("a_photo"); tap(318, 62); run(300); tap(34, 62); home();
    open("files"); run(500); pict("a_files"); home();
    // delete a real file: first a question, then the bin, never gone
    open("holiday"); run(900); pict("a_doc"); double r1 = 134 + 6 + 66 + 29; String F = R + "/Download/holiday.txt", T = R + "/DottiOS/Trash/holiday.txt";
    tap(318, r1); pict("a_sel"); tap(42 + 69 * 4, hh - 60); run(500); pict("a_ask2"); must(is(F), "still there before the yes"); tap(270, YES); run(800); pict("a_after"); must(!is(F) && is(T), "moved to the bin, not erased"); must(is(R + "/DottiOS/Trash/.nomedia"), "bin hidden from other galleries");
    // a stale look at the phone must not bring it back
    int g = gen(); long f = look(b(R), 0); must(merge(4, f, g - 1, 1) == 0, "old list refused"); must(scan(R) == 1, "new list taken");
    // copy poster.png to Documents, rename it
    tap(318, r1); tap(42, hh - 60); run(400); tap(34, 62); run(300); pict("a_up"); tap(150, 134 + 6 + 66 * 2 + 29); run(500); pict("a_indocs"); tap(235, hh - 54); run(1500); pict("a_copied"); must(is(R + "/Documents/poster.png") && is(R + "/Download/poster.png"), "copied");
    tap(318, r1); tap(42 + 69 * 3, hh - 60); run(500); pict("a_more"); home();
    open("paint"); drag(60, 200, 300, 420); tap(310, 67); run(900); home(); open("20261230_000000"); run(900); tap(318, 62); run(1200); pict("a_heart"); home();
    must(true, "end"); flush(); System.exit(n > 0 ? 1 : 0);
  }
}
