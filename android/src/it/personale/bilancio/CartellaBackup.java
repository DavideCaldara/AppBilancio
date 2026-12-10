package it.personale.bilancio;

import android.content.ContentResolver;
import android.content.Context;
import android.content.Intent;
import android.database.Cursor;
import android.net.Uri;
import android.provider.DocumentsContract;
import java.io.BufferedInputStream;
import java.io.FileInputStream;
import java.io.InputStream;
import java.io.OutputStream;
import java.util.ArrayList;
import java.util.Collections;
import java.util.HashSet;
import java.util.List;
import java.util.Set;

// Backup automatico nella cartella scelta con il selettore di Android.
public final class CartellaBackup {
    // Solo i file con questo nome si possono eliminare: gli altri non sono dell'app.
    private static final String PREFISSO = "bilancio-automatico-";
    private static final String FORMATO_NOME = PREFISSO + "\\d{8}-\\d{6}\\.db";

    private static final int PERMESSI =
            Intent.FLAG_GRANT_READ_URI_PERMISSION | Intent.FLAG_GRANT_WRITE_URI_PERMISSION;

    private CartellaBackup() {}

    // Rende permanente l'accesso alla cartella. Restituisce il suo indirizzo, o null se non si può.
    public static String conserva(Context context, String cartella) {
        try {
            Uri albero = albero(cartella);
            context.getContentResolver().takePersistableUriPermission(albero, PERMESSI);
            return albero.toString();
        } catch (Exception errore) {
            return null;
        }
    }

    // Rinuncia all'accesso permanente.
    public static void rilascia(Context context, String cartella) {
        try {
            context.getContentResolver().releasePersistableUriPermission(albero(cartella), PERMESSI);
        } catch (Exception errore) {
            // il permesso non c'era già più
        }
    }

    // Nome della cartella da mostrare, o null se non è accessibile.
    public static String nome(Context context, String cartella) {
        String[] colonne = {DocumentsContract.Document.COLUMN_DISPLAY_NAME};
        try (Cursor cursore = context.getContentResolver().query(
                documento(albero(cartella)), colonne, null, null, null)) {
            return cursore != null && cursore.moveToFirst() ? cursore.getString(0) : null;
        } catch (Exception errore) {
            return null;
        }
    }

    // Copia il file nella cartella, rilegge la copia per verificarla e solo allora elimina
    // le copie più vecchie. Vero se la copia è riuscita.
    public static boolean salva(Context context, String cartella, String percorso, String nome, int copie) {
        ContentResolver archivio = context.getContentResolver();
        Uri creato = null;
        try {
            Uri albero = albero(cartella);
            creato = DocumentsContract.createDocument(archivio, documento(albero), "application/octet-stream", nome);
            if (creato == null) return false;
            copia(archivio, percorso, creato);
            if (!uguali(archivio, percorso, creato)) throw new Exception("copia diversa dall'originale");
            sfoltisci(archivio, albero, copie);
            return true;
        } catch (Exception errore) {
            if (creato != null) elimina(archivio, creato);
            return false;
        }
    }

    // L'indirizzo ricostruito dall'identificativo ha sempre la stessa codifica, quella
    // con cui Android ha concesso il permesso.
    private static Uri albero(String cartella) {
        Uri uri = Uri.parse(cartella);
        return DocumentsContract.buildTreeDocumentUri(uri.getAuthority(), DocumentsContract.getTreeDocumentId(uri));
    }

    private static Uri documento(Uri albero) {
        return DocumentsContract.buildDocumentUriUsingTree(albero, DocumentsContract.getTreeDocumentId(albero));
    }

    private static void copia(ContentResolver archivio, String percorso, Uri destinazione) throws Exception {
        try (InputStream ingresso = new FileInputStream(percorso);
             OutputStream uscita = archivio.openOutputStream(destinazione, "w")) {
            if (uscita == null) throw new Exception("cartella non scrivibile");
            byte[] buffer = new byte[65536];
            int letti;
            while ((letti = ingresso.read(buffer)) != -1) uscita.write(buffer, 0, letti);
        }
    }

    private static boolean uguali(ContentResolver archivio, String percorso, Uri copia) throws Exception {
        try (InputStream originale = new BufferedInputStream(new FileInputStream(percorso), 65536);
             InputStream grezzo = archivio.openInputStream(copia)) {
            if (grezzo == null) return false;
            InputStream riletto = new BufferedInputStream(grezzo, 65536);
            int byteOriginale;
            do {
                byteOriginale = originale.read();
                if (byteOriginale != riletto.read()) return false;
            } while (byteOriginale != -1);
            return true;
        }
    }

    // Tiene la copia più recente di ciascuno degli ultimi giorni con una copia: rifarne
    // più d'una nello stesso giorno non fa perdere quelle dei giorni precedenti.
    private static void sfoltisci(ContentResolver archivio, Uri albero, int copie) {
        Uri contenuto = DocumentsContract.buildChildDocumentsUriUsingTree(albero,
                DocumentsContract.getTreeDocumentId(albero));
        String[] colonne = {DocumentsContract.Document.COLUMN_DISPLAY_NAME,
                DocumentsContract.Document.COLUMN_DOCUMENT_ID};
        List<String[]> trovate = new ArrayList<>();
        try (Cursor cursore = archivio.query(contenuto, colonne, null, null, null)) {
            while (cursore != null && cursore.moveToNext()) {
                String nome = cursore.getString(0);
                if (nome != null && nome.matches(FORMATO_NOME))
                    trovate.add(new String[] {nome, cursore.getString(1)});
            }
        } catch (Exception errore) {
            return; // la copia nuova c'è: si sfoltirà la prossima volta
        }
        // Il nome contiene data e ora: dalla più recente alla più vecchia.
        Collections.sort(trovate, (a, b) -> b[0].compareTo(a[0]));
        Set<String> giorni = new HashSet<>();
        for (String[] copia : trovate) {
            String giorno = copia[0].substring(PREFISSO.length(), PREFISSO.length() + 8);
            boolean nuovoGiorno = !giorni.contains(giorno);
            if (nuovoGiorno && giorni.size() < copie)
                giorni.add(giorno);
            else
                elimina(archivio, DocumentsContract.buildDocumentUriUsingTree(albero, copia[1]));
        }
    }

    private static void elimina(ContentResolver archivio, Uri documento) {
        try {
            DocumentsContract.deleteDocument(archivio, documento);
        } catch (Exception errore) {
            // resta un file in più nella cartella
        }
    }
}
