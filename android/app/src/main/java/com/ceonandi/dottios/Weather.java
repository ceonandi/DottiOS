package com.ceonandi.dottios;

import android.net.Uri;
import org.json.JSONArray;
import org.json.JSONObject;

/** The forecast, from Open-Meteo (open-meteo.com), without an account and without the phone's location. */
final class Weather {
    static void ask(String town) {
        App.run(App.net, () -> {
            try {
                final JSONArray g = new JSONObject(Web.text("https://geocoding-api.open-meteo.com/v1/search?count=1&name=" + Uri.encode(town))).optJSONArray("results");
                if (g == null || g.length() == 0) { Core.tell(19, "0"); return; }
                final JSONObject p = g.getJSONObject(0);
                final JSONObject w = new JSONObject(Web.text("https://api.open-meteo.com/v1/forecast?timezone=auto&forecast_days=7&current=temperature_2m,apparent_temperature,relative_humidity_2m,wind_speed_10m,weather_code,is_day&daily=temperature_2m_max,temperature_2m_min,weather_code,precipitation_probability_max&latitude=" + p.getDouble("latitude") + "&longitude=" + p.getDouble("longitude")));
                final JSONObject c = w.getJSONObject("current"), d = w.getJSONObject("daily");
                final StringBuilder s = new StringBuilder("1");
                for (String k : new String[]{"temperature_2m", "apparent_temperature", "relative_humidity_2m", "wind_speed_10m"}) s.append('\t').append(Math.round(c.getDouble(k)));
                s.append('\t').append(code(c.getInt("weather_code"))).append('\t').append(c.getInt("is_day"));
                for (String k : new String[]{"temperature_2m_max", "temperature_2m_min", "weather_code", "precipitation_probability_max"}) for (int i = 0; i < 7; i++) { final double v = d.getJSONArray(k).optDouble(i, -1); s.append('\t').append(k.equals("weather_code") ? code((int) v) : Math.round(v)); }
                Core.tell(19, s.append('\t').append(P.clean(p.getString("name"))).toString());
            } catch (Exception e) { Core.tell(19, "0"); }
        });
    }
    private static int code(int c) { return c <= 1 ? 0 : c == 2 ? 1 : c == 3 ? 2 : c <= 48 ? 3 : c == 65 || c == 82 || c == 67 ? 5 : c <= 67 || c >= 80 && c < 82 ? 4 : c <= 77 || c == 85 || c == 86 ? 6 : 7; }
}
