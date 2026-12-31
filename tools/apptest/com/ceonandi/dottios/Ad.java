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
    if (look) { Core.open("themes"); calm(); save(OUT + "themes.jpg"); drag(180, 640, 180, 300, 5); calm(); save(OUT + "themes2.jpg"); Core.home(); Core.open("icons"); calm(); save(OUT + "icons.jpg"); drag(180, 640, 180, 300, 5); calm(); save(OUT + "icons2.jpg"); Core.home(); Core.open("wallpaper"); calm(); save(OUT + "wall.jpg"); System.exit(0); }
    System.exit(0);
  }
}
