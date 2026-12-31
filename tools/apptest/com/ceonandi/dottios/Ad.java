package com.ceonandi.dottios;
import java.awt.image.*; import java.io.*; import java.util.*; import javax.imageio.*; import javax.imageio.stream.*;
/** Records real DottiOS screens for the ad, with sample photos and files made for it. 30 pictures a second. */
public class Ad {
  static String dir; static int k; static final int W = Core.W, H = Core.H, hh = H / 2; static final String OUT = "/home/claude/ad/cap/";
  static void save(String f) throws Exception { int[] a = new int[W * H]; Core.shot(a); BufferedImage i = new BufferedImage(W, H, BufferedImage.TYPE_INT_RGB); int[] p = ((DataBufferInt) i.getRaster().getDataBuffer()).getData(); for (int n = 0; n < a.length; n++) p[n] = (a[n] & 255) << 16 | a[n] & 0xff00 | a[n] >> 16 & 255; ImageWriter w = ImageIO.getImageWritersByFormatName("jpg").next(); ImageWriteParam q = w.getDefaultWriteParam(); q.setCompressionMode(ImageWriteParam.MODE_EXPLICIT); q.setCompressionQuality(.95f); try (ImageOutputStream o = ImageIO.createImageOutputStream(new File(f))) { w.setOutput(o); w.write(null, new IIOImage(i, null, null), q); } w.dispose(); }
  static void rec(String d) { dir = OUT + d; new File(dir).mkdirs(); k = 0; } static void end() { System.out.println(dir + " " + k); dir = null; }
  static void step(int n) throws Exception { for (int i = 0; i < n; i++) { Core.t += 33; while (!Core.later.isEmpty()) Core.later.poll().run(); if (Core.frame(Core.t, 1799001000 + Core.t / 1000) != 0) Core.present(); if (dir != null) { Thread.sleep(6); save(String.format("%s/%04d.jpg", dir, k++)); } } }
  static void tap(double x, double y) throws Exception { Core.touch(0, (float) x * 2, (float) y * 2); step(2); Core.touch(2, (float) x * 2, (float) y * 2); step(1); }
  static void drag(double x, double y, double z, double q, int n) throws Exception { Core.touch(0, (float) x * 2, (float) y * 2); step(1); for (int i = 1; i <= n; i++) { double e = i / (double) n; Core.touch(1, (float) (x + (z - x) * e) * 2, (float) (y + (q - y) * e) * 2); step(1); } Core.touch(2, (float) z * 2, (float) q * 2); step(1); }
  static void calm() throws Exception { for (int i = 0; i < 60; i++) { Thread.sleep(10); step(1); } }
  public static void main(String[] v) throws Exception {
    String R = "/tmp/adph", D = "/tmp/adpd"; boolean look = v.length > 0; new File(D + "/ns").mkdirs(); for (File f : new File("netsurf/assets/ns").listFiles()) java.nio.file.Files.copy(f.toPath(), new File(D + "/ns/" + f.getName()).toPath(), java.nio.file.StandardCopyOption.REPLACE_EXISTING); for (File f : new File(D).listFiles()) if (f.isFile()) f.delete();
    Core.surface("x"); Core.start(Core.b(D), Core.b(D), Core.b("Android"), W, H, Core.BASE, 7); Core.battery(.86f, 0); Core.root(4, Core.b(R)); Core.surface("x");
    rec("hello"); step(100); end(); tap(180, hh - 128); step(35); for (int i = 0; i < 4; i++) { tap(180, hh - 52); step(20); } tap(180, hh - 290); step(30); tap(180, hh - 44); step(30); tap(180, hh - 33); step(30); tap(180, hh - 74); step(45);
    Core.scan(R); step(400);
    save(OUT + "home0.jpg");
    save(OUT + "home0.jpg");
    // eight looks: the theme is tapped in Themes, then the home screen is shown
    double[][] at = {{100, 150}, {262, 150}, {100, 292}, {262, 292}, {100, 434}, {262, 434}, {100, 576}, {262, 576}}; String[] nm = {"picnic", "night", "lemonade", "ink", "orchid", "dunes", "jungle", "bubbles"};
    for (int i = 1; i < 9; i++) { int q = i % 8; Core.open("themes"); calm(); drag(180, 640, 180, 300, 5); calm(); tap(at[q][0], at[q][1]); step(20); Core.home(); step(60); save(OUT + "theme_" + nm[q] + ".jpg"); }
    // icons: the icon settings page from Settings
    Core.open("dottipics"); step(40); calm(); for (int i = 0; i < 40; i++) step(1); rec("pics"); step(12); drag(180, 620, 180, 330, 9); step(26); drag(180, 330, 180, 640, 8); step(22); tap(300, 190); step(40); end(); save(OUT + "photo.jpg"); Core.home(); step(10);
    Core.open("dottipics"); step(20); tap(34, 62); step(20); tap(180, 131); step(10); calm(); rec("albums"); step(30); end(); Core.home(); step(10);
    Core.open("dottifiles"); step(40); rec("files"); step(16); drag(180, 640, 180, 380, 9); step(26); end(); Core.home(); step(10); Core.open("Download"); calm(); save(OUT + "download.jpg"); rec("download"); step(20); end(); Core.home(); step(10);
    Core.open("dottisearch"); step(30); tap(120, 63); step(12); rec("search"); for (char c : "example.com".toCharArray()) { Core.key(c); step(2); } step(4); Core.key('\n'); step(6); for (int i = 0; i < 20; i++) { Thread.sleep(40); step(1); } step(16); drag(180, 600, 180, 360, 9); for (int i = 0; i < 24; i++) { Thread.sleep(15); step(1); } end();
    System.exit(0);
  }
}
