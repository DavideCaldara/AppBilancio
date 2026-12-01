package it.personale.bilancio;

import android.content.ClipData;
import android.content.Context;
import android.content.Intent;
import android.net.Uri;
import androidx.core.content.FileProvider;
import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;

public final class CondivisioneFile {
    private CondivisioneFile() {}

    public static boolean condividi(Context context, String percorso, String tipo, String titolo) {
        try {
            File file = new File(percorso);
            Uri uri = FileProvider.getUriForFile(context,
                    context.getPackageName() + ".qtprovider", file);
            Intent invio = new Intent(Intent.ACTION_SEND);
            invio.setType(tipo);
            invio.putExtra(Intent.EXTRA_STREAM, uri);
            invio.setClipData(ClipData.newUri(context.getContentResolver(), file.getName(), uri));
            invio.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
            Intent scelta = Intent.createChooser(invio, titolo);
            scelta.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
            scelta.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
            context.startActivity(scelta);
            return true;
        } catch (Exception errore) {
            return false;
        }
    }

    public static boolean copiaUri(Context context, String uriTesto, String destinazione) {
        try (InputStream ingresso = context.getContentResolver().openInputStream(Uri.parse(uriTesto));
             FileOutputStream uscita = new FileOutputStream(destinazione)) {
            if (ingresso == null) return false;
            byte[] buffer = new byte[8192];
            int letti;
            while ((letti = ingresso.read(buffer)) != -1) uscita.write(buffer, 0, letti);
            return true;
        } catch (Exception errore) {
            return false;
        }
    }
}
