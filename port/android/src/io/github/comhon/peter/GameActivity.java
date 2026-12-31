package io.github.comhon.peter;

import android.app.Activity;
import android.content.Intent;
import android.os.Bundle;
import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;

/**
 * The start of an application made by the editor (the "game" template): the program is in the assets of the application
 * (assets/program.petprg); it is copied to the private folder once (again when the application is updated) and played by PlayerActivity.
 */
public class GameActivity extends Activity
{
  @Override protected void onCreate(Bundle b)
  {
    super.onCreate(b);
    try
    {
      File dir = getFilesDir();
      File f = new File(dir, "program.petprg");
      long stamp = getPackageManager().getPackageInfo(getPackageName(), 0).lastUpdateTime;
      File mark = new File(dir, "program.stamp");
      boolean fresh = f.exists() && mark.exists() && mark.lastModified() == stamp;
      if (!fresh)
      {
        InputStream in = getAssets().open("program.petprg");
        FileOutputStream out = new FileOutputStream(f);
        byte[] buf = new byte[65536];
        for (int n; (n = in.read(buf)) > 0;) out.write(buf, 0, n);
        out.close(); in.close();
        mark.createNewFile();
        mark.setLastModified(stamp);
      }
      Intent i = new Intent(this, PlayerActivity.class);
      i.putExtra("path", f.getAbsolutePath());
      i.putExtra("name", getApplicationInfo().loadLabel(getPackageManager()).toString());
      startActivity(i);
    }
    catch (Exception e)
    {
      android.widget.Toast.makeText(this, "Cannot start the program: " + e, android.widget.Toast.LENGTH_LONG).show();
    }
    finish();
  }
}
