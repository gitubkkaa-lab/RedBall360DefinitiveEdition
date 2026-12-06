import com.jpexs.decompiler.flash.SWF;
import com.jpexs.decompiler.flash.tags.*;
import com.jpexs.decompiler.flash.tags.base.*;
import com.jpexs.decompiler.flash.types.*;
import com.jpexs.decompiler.flash.timeline.Timeline;
import com.jpexs.decompiler.flash.exporters.commonshape.*;
import com.jpexs.helpers.SerializableImage;
import javax.imageio.ImageIO;
import java.awt.image.BufferedImage;
import java.io.*;
import java.util.*;
// usage: Render swf zoom jobs.txt  ; jobs lines: charId frame outfile   ; prints: outfile Xmin Ymin w h  (rect twips, image px)
// also "bounds charId" prints plain bounds (no filters); "notext spriteId" takes the text fields out of a sprite for
// the jobs after it (a comic page drawn without its texts, which the engine draws translated).
// env RENDER_RECOLOR="shape:rrggbb:rrggbb,...": a shape's solid fills of the first colour are drawn in the second
// (Red Ball 3's teeth, dark red in the SWF, drawn white)
// env RENDER_WHITEN="bitmap@y,x0,x1,amount@...;...": a bitmap's pixels on row y from x0 to x1 are moved toward white by
// amount (half as much at the two ends): the teeth of the face in Red Ball 3's health bar, a small photo
public class Render {
  public static void main(String[] a) throws Exception {
    SWF swf = new SWF(new BufferedInputStream(new FileInputStream(a[0])), false);
    double zoom0 = Double.parseDouble(a[1]);
    BufferedReader br = new BufferedReader(new FileReader(a[2]));
    PrintStream out = new PrintStream(new FileOutputStream(a[3]));
    String rc = System.getenv("RENDER_RECOLOR");
    if (rc != null) for (String r : rc.split(",")) if (!r.isEmpty()) {
      String[] q = r.split(":");
      recolor((ShapeTag) swf.getCharacter(Integer.parseInt(q[0])), Integer.parseInt(q[1], 16), Integer.parseInt(q[2], 16));
    }
    String wh = System.getenv("RENDER_WHITEN");
    if (wh != null) for (String r : wh.split(";")) if (!r.isEmpty()) {
      String[] q = r.split("@");
      ImageTag it = (ImageTag) swf.getCharacter(Integer.parseInt(q[0]));
      BufferedImage src = it.getImageCached().getBufferedImage();
      BufferedImage im = new BufferedImage(src.getWidth(), src.getHeight(), BufferedImage.TYPE_INT_ARGB);
      im.getGraphics().drawImage(src, 0, 0, null);
      for (int i = 1; i < q.length; i++) {
        String[] v = q[i].split(",");
        int y = Integer.parseInt(v[0]), x0 = Integer.parseInt(v[1]), x1 = Integer.parseInt(v[2]);
        double amt = Double.parseDouble(v[3]);
        for (int x = x0; x <= x1; x++) {
          double w = amt * (x == x0 || x == x1 ? 0.6 : 1);
          int c = im.getRGB(x, y), o = c & 0xff000000;
          for (int sh = 0; sh < 24; sh += 8) { int k = (c >> sh) & 255; o |= ((int) (k + (250 - k) * w)) << sh; }
          im.setRGB(x, y, o);
        }
      }
      ByteArrayOutputStream bo = new ByteArrayOutputStream();
      ImageIO.write(im, "png", bo);
      it.setImage(bo.toByteArray());
    }
    String line;
    while ((line = br.readLine()) != null) {
      String[] p = line.trim().split(" ");
      if (p.length < 2) continue;
      try {
      if (p[0].equals("notext")) {
        DefineSpriteTag sp = (DefineSpriteTag) swf.getCharacter(Integer.parseInt(p[1]));
        List<Tag> drop = new ArrayList<>();
        for (Tag t : sp.getTags())
          if (t instanceof PlaceObjectTypeTag && swf.getCharacter(((PlaceObjectTypeTag) t).getCharacterId()) instanceof DefineEditTextTag) drop.add(t);
        for (Tag t : drop) sp.removeTag(t);
        sp.resetTimeline();
        out.println("notext " + p[1] + " " + drop.size());
        continue;
      }
      if (p[0].equals("bounds")) {
        CharacterTag ct = swf.getCharacter(Integer.parseInt(p[1]));
        RECT r = ((BoundedTag) ct).getRect();
        out.println("bounds " + p[1] + " " + r.Xmin + " " + r.Ymin + " " + r.Xmax + " " + r.Ymax);
        continue;
      }
      int id = Integer.parseInt(p[0]); int frame = Integer.parseInt(p[1]); String file = p[2]; double zoom = p.length > 3 ? Double.parseDouble(p[3]) : zoom0;
      CharacterTag ct = swf.getCharacter(id);
      BufferedImage bi; RECT rect;
      if (ct instanceof DefineSpriteTag) {
        Timeline tim = ((DefineSpriteTag) ct).getTimeline();
        rect = tim.getDisplayRectWithFilters();
        bi = SWF.frameToImageGet(tim, frame, 0, null, 0, rect, new Matrix(), null, null, zoom, true, 1).getBufferedImage();
      } else {
        DrawableTag dt = (DrawableTag) ct;
        rect = dt.getRectWithFilters();
        int w = (int) Math.ceil(rect.getWidth() * zoom / SWF.unitDivisor), h = (int) Math.ceil(rect.getHeight() * zoom / SWF.unitDivisor);
        if (w < 1) w = 1; if (h < 1) h = 1;
        SerializableImage img = new SerializableImage(w, h, SerializableImage.TYPE_INT_ARGB_PRE);
        img.fillTransparent();
        Matrix m2 = Matrix.getScaleInstance(zoom);
        m2.translate(-rect.Xmin, -rect.Ymin);
        dt.toImage(frame, 0, frame, new RenderContext(), img, img, false, m2, new Matrix(), m2, m2, new CXFORMWITHALPHA(), zoom, false, new ExportRectangle(rect), new ExportRectangle(rect), true, Timeline.DRAW_MODE_ALL, 0, true, 1);
        bi = img.getBufferedImage();
      }
      BufferedImage conv = new BufferedImage(bi.getWidth(), bi.getHeight(), BufferedImage.TYPE_INT_ARGB);
      conv.getGraphics().drawImage(bi, 0, 0, null);
      ImageIO.write(conv, "png", new File(file));
      out.println(file + " " + rect.Xmin + " " + rect.Ymin + " " + bi.getWidth() + " " + bi.getHeight());
      } catch (Throwable e) { out.println("ERR " + line + " " + e); }
    }
    out.close();
  }
  static void recolor(ShapeTag st, int from, int to) {
    SHAPEWITHSTYLE sh = st.getShapes();
    List<FILLSTYLEARRAY> arrays = new ArrayList<>();
    arrays.add(sh.fillStyles);
    for (com.jpexs.decompiler.flash.types.shaperecords.SHAPERECORD r : sh.shapeRecords)
      if (r instanceof com.jpexs.decompiler.flash.types.shaperecords.StyleChangeRecord) {
        FILLSTYLEARRAY fa = ((com.jpexs.decompiler.flash.types.shaperecords.StyleChangeRecord) r).fillStyles;
        if (fa != null) arrays.add(fa);
      }
    for (FILLSTYLEARRAY fa : arrays)
      for (FILLSTYLE f : fa.fillStyles) {
        if (f.fillStyleType != FILLSTYLE.SOLID || f.color == null) continue;
        if (((f.color.red << 16) | (f.color.green << 8) | f.color.blue) != from) continue;
        f.color.red = (to >> 16) & 255; f.color.green = (to >> 8) & 255; f.color.blue = to & 255;
      }
  }
}
