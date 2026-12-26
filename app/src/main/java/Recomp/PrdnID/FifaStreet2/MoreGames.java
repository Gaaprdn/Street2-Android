package Recomp.PrdnID.FifaStreet2;

import android.content.Context;

import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.net.HttpURLConnection;
import java.net.URL;
import java.nio.charset.StandardCharsets;

import org.json.JSONArray;
import org.json.JSONObject;

// 0.3.10: daftar MORE GAME di pengaturan, dibaca dari `more_games.json` di root repo GitHub (seperti notice.json),
// lalu disimpan ke files/more_games.tsv untuk dibaca menu native. Offline: daftar terakhir tetap dipakai.
final class MoreGames {
    private MoreGames() {}

    static void refresh(Context context) {
        final Context app = context.getApplicationContext();
        final String repo = app.getString(R.string.github_repo).trim();
        if (repo.isEmpty()) return;
        new Thread(() -> {
            try {
                fetch(app, repo);
            } catch (Exception e) {
                // offline atau file belum ada: daftar lama dibiarkan
            }
        }, "MoreGames").start();
    }

    private static void fetch(Context app, String repo) throws Exception {
        HttpURLConnection c = (HttpURLConnection) new URL("https://raw.githubusercontent.com/" + repo + "/HEAD/more_games.json").openConnection();
        c.setConnectTimeout(8000);
        c.setReadTimeout(8000);
        c.setRequestProperty("User-Agent", "Street2-Android");
        try {
            if (c.getResponseCode() != 200) return;
            ByteArrayOutputStream body = new ByteArrayOutputStream();
            try (InputStream in = c.getInputStream()) {
                byte[] buf = new byte[4096];
                for (int n; (n = in.read(buf)) > 0;) {
                    body.write(buf, 0, n);
                    if (body.size() > 16384) return;
                }
            }
            JSONArray list = new JSONObject(body.toString("UTF-8")).getJSONArray("game");
            StringBuilder out = new StringBuilder();
            for (int i = 0; i < Math.min(list.length(), 20); i++) {
                JSONObject g = list.getJSONObject(i);
                String title = g.optString("judul", "").replaceAll("\\s+", " ").trim();
                String url = g.optString("tautan", "").trim();
                if (title.isEmpty() || !(url.startsWith("https://") || url.startsWith("http://")) || url.matches(".*\\s.*")) continue;
                out.append(title, 0, Math.min(title.length(), 60)).append('\t').append(url).append('\n');
            }
            File tmp = new File(app.getFilesDir(), "more_games.tmp");
            try (FileOutputStream file = new FileOutputStream(tmp)) {
                file.write(out.toString().getBytes(StandardCharsets.UTF_8));
            }
            tmp.renameTo(new File(app.getFilesDir(), "more_games.tsv"));
        } finally {
            c.disconnect();
        }
    }
}
