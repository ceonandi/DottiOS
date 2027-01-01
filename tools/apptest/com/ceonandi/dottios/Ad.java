package com.ceonandi.dottios;
import java.awt.image.*; import java.io.*; import java.util.*; import javax.imageio.*; import javax.imageio.stream.*;
/** Records real DottiOS screens for the ad, with sample photos and invented apps made for it. 30 pictures a second. */
public class Ad {
  static String dir; static int k; static final int W = Core.W, H = Core.H, hh = H / 2; static String OUT;
  static void save(String f) throws Exception { int[] a = new int[W * H]; Core.shot(a); BufferedImage i = new BufferedImage(W, H, BufferedImage.TYPE_INT_RGB); int[] p = ((DataBufferInt) i.getRaster().getDataBuffer()).getData(); for (int n = 0; n < a.length; n++) p[n] = (a[n] & 255) << 16 | a[n] & 0xff00 | a[n] >> 16 & 255; ImageWriter w = ImageIO.getImageWritersByFormatName("jpg").next(); ImageWriteParam q = w.getDefaultWriteParam(); q.setCompressionMode(2); q.setCompressionQuality(.94f); try (ImageOutputStream o = ImageIO.createImageOutputStream(new File(f))) { w.setOutput(o); w.write(null, new IIOImage(i, null, null), q); } w.dispose(); }
  static void rec(String d) { dir = OUT + d; new File(dir).mkdirs(); k = 0; } static void end() { System.out.println(dir + " " + k); dir = null; }
  static void step(int n) throws Exception { for (int i = 0; i < n; i++) { Core.t += 33; while (!Core.later.isEmpty()) Core.later.poll().run(); if (Core.frame(Core.t, 1799917200 + Core.t / 1000) != 0) Core.present(); if (dir != null) { Thread.sleep(3); save(String.format("%s/%04d.jpg", dir, k++)); } else Thread.sleep(2); } }
  static void down(double x, double y) { Core.touch(0, (float) x * 2, (float) y * 2); } static void to(double x, double y) { Core.touch(1, (float) x * 2, (float) y * 2); } static void up(double x, double y) { Core.touch(2, (float) x * 2, (float) y * 2); }
  static void tap(double x, double y) throws Exception { down(x, y); step(2); up(x, y); step(1); }
  static void drag(double x, double y, double z, double q, int n) throws Exception { down(x, y); step(1); for (int i = 1; i <= n; i++) { double e = i / (double) n; to(x + (z - x) * e, y + (q - y) * e); step(1); } up(z, q); step(1); }
  static void set(String s, int v) throws Exception { Core.feed(99, Core.b(s + "\t" + v)); step(20); }
  public static void main(String[] v) throws Exception {
    boolean hu = v.length > 0 && v[0].equals("hu"); OUT = "/home/claude/ad/cap7" + (hu ? "hu/" : "en/"); String R = "/tmp/adph", D = "/tmp/adpd7"; new File(D).mkdirs();
    Core.surface("x"); Core.start(Core.b(D), Core.b(D), Core.b("Android"), W, H, Core.BASE | 256, 7); Core.battery(.86f, 0); Core.root(4, Core.b(R)); Core.surface("x");
    step(95); tap(180, hh - 128); step(35); for (int i = 0; i < 4; i++) { tap(180, hh - 52); step(25); } tap(180, hh - 332); step(30); tap(180, hh - 44); step(30); tap(180, hh - 33); step(30); tap(180, hh - 74); step(45);
    Core.scan(R); step(200);
    { String[] N = {"Sunny", "Pocket", "Kettle", "Trails", "Postbox", "Looply", "Fern", "Pixelpie", "Dawn", "Radio", "Munch", "Lamp"}; StringBuilder s = new StringBuilder(); for (int i = 0; i < 12; i++) s.append("ad.x" + i + "/.A\t0\t" + N[i] + "\n"); Core.feed(2, Core.b(s.toString())); step(4);
      for (int i = 0; i < 12; i++) { BufferedImage m = new BufferedImage(96, 96, 1); java.awt.Graphics2D g = m.createGraphics(); g.setRenderingHint(java.awt.RenderingHints.KEY_ANTIALIASING, java.awt.RenderingHints.VALUE_ANTIALIAS_ON); g.setPaint(new java.awt.GradientPaint(0, 0, java.awt.Color.getHSBColor(i / 12f, .62f, 1), 0, 96, java.awt.Color.getHSBColor(i / 12f + .03f, .8f, .78f))); g.fillRect(0, 0, 96, 96); g.setColor(java.awt.Color.WHITE); switch (i % 4) { case 0: g.fillOval(30, 30, 36, 36); break; case 1: g.fillRoundRect(28, 32, 40, 34, 14, 14); break; case 2: g.fillArc(26, 26, 44, 44, 20, 280); break; default: g.fillPolygon(new int[]{48, 72, 24}, new int[]{26, 68, 68}, 3); } Core.icon(i, m.getRGB(0, 0, 96, 96, null, 0, 96)); } }
    int[] h = new int[3]; for (int i = 0; i < 3; i++) { int q = 0x811c9dc5; for (char c : ("ad.x" + (i == 0 ? 4 : i == 1 ? 3 : 9) + "/.A").toCharArray()) q = (q ^ c) * 16777619; h[i] = q | 1; } long now = 1799917200L + 300; String[] X = new String[3]; for (int i = 0; i < 3; i++) X[i] = Integer.toHexString(h[i]);
    Core.feed(4, Core.b("1\t1\t0\t55\t0\t0\t1\t1\t1\t0\t0\t0\t" + X[0])); set("lang", hu ? 1 : 0); set("lw", 1); set("clk", 1); set("dk", 1);
    String nn = "1\t" + X[0] + "\t" + now + "\t3\tPostbox\tLili\tDid you see the sunrise?\n2\t" + X[0] + "\t" + now + "\t3\tPostbox\tBence\tTraining at six\n3\t" + X[0] + "\t" + now + "\t3\tPostbox\tMum\tDinner on Sunday?\n4\t" + X[1] + "\t" + now + "\t1\tTrails\tNew route\t7 km along the river\n5\t" + X[2] + "\t" + now + "\t1\tRadio\tOn air\tMorning show\n";
    if (hu) nn = nn.replace("Did you see the sunrise?", "Láttad a napfelkeltét?").replace("Training at six", "Hatkor edzés").replace("\tMum\tDinner on Sunday?", "\tAnya\tVasárnap ebéd?").replace("New route", "Új útvonal").replace("7 km along the river", "7 km a folyó mentén").replace("On air", "Adásban").replace("Morning show", "Reggeli műsor");
    // 1 lock screen and into home
    Core.feed(3, Core.b(nn)); set("lock", 1); step(40); rec("lock"); step(34); drag(180, 720, 180, 250, 9); step(50); end();
    // 2 an app opens from its icon, scrolls, and goes back into it
    double ix = 57, iy = 320; rec("open"); step(6); tap(ix, iy); step(40); drag(180, 620, 180, 300, 8); step(24); drag(180, hh - 4, 200, 420, 9); step(40); end();
    // 3 control centre: open, slide, edit
    rec("control"); step(4); drag(330, 4, 320, 420, 8); step(24); { down(299, 215); step(2); for (int i = 1; i <= 14; i++) { to(299, 215 + i * 6); step(1); } for (int i = 14; i >= 3; i--) { to(299, 215 + i * 6); step(1); } up(299, 233); step(12); } tap(326, 62); step(20); { down(70, 293); step(2); for (int i = 1; i <= 18; i++) { to(70 + i * 1.5, 293 + i * 5.2); step(1); } up(97, 387); step(24); } tap(304, 61); step(18); end(); drag(180, hh - 5, 180, 300, 6); step(40);
    // 4 notifications in groups
    rec("notes"); step(4); drag(120, 4, 120, 640, 9); step(26); tap(180, 262); step(50); end(); drag(180, hh - 5, 180, 200, 6); step(40);
    // 5 home editing
    rec("edit"); step(4); down(180, 620); step(18); up(180, 620); step(18); { down(ix, 320); step(2); for (int i = 1; i <= 22; i++) { to(ix + i * 9.2, 320 + i * 5); step(1); } step(8); up(ix + 202, 430); step(26); } tap(306, 27); step(14); end();
    // 6 looks
    set("home", 1); int z = 0; for (int[] q : new int[][]{{0, 0, 0}, {2, 0, 0}, {7, 0, 1}, {4, 1, 0}, {3, 1, 1}, {6, 0, 0}, {1, 1, 0}, {5, 0, 1}}) { set("wall", q[0]); set("dark", q[1]); set("gico", q[2]); drag(180, 720, 180, 250, 8); step(40); save(OUT + "look" + z++ + ".jpg"); set("lock", 1); step(40); save(OUT + "lk" + (z - 1) + ".jpg"); set("home", 1); } set("gico", 0); set("dark", 0); set("wall", 0);
    // 7 the library
    for (int i = 0; i < 3; i++) { drag(300, 420, 60, 420, 5); step(16); } rec("library"); step(20); end();
    System.exit(0);
  }
}
