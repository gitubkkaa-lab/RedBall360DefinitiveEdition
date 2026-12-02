import com.jpexs.decompiler.flash.SWF;
import com.jpexs.decompiler.flash.tags.*;
import com.jpexs.decompiler.flash.tags.base.*;
import com.jpexs.decompiler.flash.types.RECT;
import java.io.*;
public class Rects {
  public static void main(String[] a) throws Exception {
    SWF swf = new SWF(new BufferedInputStream(new FileInputStream(a[0])), false);
    for (Tag t : swf.getTags()) {
      if (t instanceof DefineSpriteTag) {
        DefineSpriteTag s = (DefineSpriteTag) t;
        RECT r = s.getTimeline().getDisplayRectWithFilters();
        System.out.println("sprite " + s.getCharacterId() + " " + r.Xmin + " " + r.Ymin + " " + r.Xmax + " " + r.Ymax);
      }
    }
  }
}
