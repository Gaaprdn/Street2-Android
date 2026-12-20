package Recomp.PrdnID.FifaStreet2;

import android.app.Activity;
import android.app.Dialog;
import android.content.Context;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.Rect;
import android.graphics.RectF;
import android.graphics.Typeface;
import android.graphics.drawable.ColorDrawable;
import android.os.Build;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.View;
import android.view.ViewGroup;
import android.view.Window;
import android.view.WindowInsets;
import android.view.WindowInsetsController;
import android.view.WindowManager;

import java.io.IOException;
import java.io.InputStream;
import java.util.Locale;

// The import screen as the user's mockup has it (1493x672): the picture without its bar and numbers
// (assets/street/bg_import.jpg, tools/import_art.py), with the yellow paint of the bar, the size and the percent
// drawn live over it. In Indonesian the title and "Batal" are the picture's own; other languages are painted over.
// "Batal" asks first, on the same page.
final class StreetImport {
    private static final float DW = 1493f, DH = 672f;
    // the bar's paint: where it was cut from, where its splattered head starts, where it ended in the mockup (43%)
    private static final int FILL_X = 308, FILL_Y = 266, HEAD_X = 648, END_X = 721;
    private static final float TRACK_X = 313f, TRACK_W = 942f;
    private static final RectF CANCEL = new RectF(657f, 420f, 851f, 488f);
    private static final RectF YES = new RectF(420f, 425f, 735f, 487f);
    private static final RectF NO = new RectF(767f, 425f, 1082f, 487f);

    private final Activity activity;
    private final Dialog dialog;
    private final Scene scene;
    private final Runnable onCancel;
    private float fraction;
    private boolean unknown, asking;
    private String sizeText = "", percentText = "", question = "";

    StreetImport(Activity activity, String file, Runnable onCancel) {
        this.activity = activity;
        this.onCancel = onCancel;
        question = activity.getString(R.string.cancel_import_text, file);
        sizeText = activity.getString(R.string.import_starting);
        dialog = new Dialog(activity, android.R.style.Theme_DeviceDefault_NoActionBar);
        dialog.requestWindowFeature(Window.FEATURE_NO_TITLE);
        scene = new Scene(activity);
        dialog.setContentView(scene, new ViewGroup.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.MATCH_PARENT));
        dialog.setCancelable(false);
        Window w = dialog.getWindow();
        if (w != null) {
            w.setBackgroundDrawable(new ColorDrawable(Color.BLACK));
            w.setLayout(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT);
            w.addFlags(WindowManager.LayoutParams.FLAG_FULLSCREEN | WindowManager.LayoutParams.FLAG_LAYOUT_IN_SCREEN
                    | WindowManager.LayoutParams.FLAG_LAYOUT_NO_LIMITS | WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
            if (Build.VERSION.SDK_INT >= 28) {
                WindowManager.LayoutParams lp = w.getAttributes();
                lp.layoutInDisplayCutoutMode = Build.VERSION.SDK_INT >= 30
                        ? WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_ALWAYS
                        : WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES;
                w.setAttributes(lp);
            }
        }
        dialog.setOnShowListener(d -> {
            hideBars();
            scene.requestFocus();
        });
        scene.setOnSystemUiVisibilityChangeListener(visibility -> hideBars());
    }

    void show() {
        try {
            dialog.show();
        } catch (RuntimeException e) {
            // the activity is going away: nothing to show on
        }
    }

    void dismiss() {
        try {
            dialog.dismiss();
        } catch (RuntimeException e) {
            // already gone
        }
    }

    // size <= 0: the length is not known, the paint's head slides along and there is no percent
    void progress(long copied, long size) {
        unknown = size <= 0;
        if (unknown) {
            sizeText = String.format(Locale.getDefault(), "%.2f GB", copied / 1e9);
            percentText = "";
        } else {
            fraction = Math.min(1f, (float) copied / size);
            sizeText = activity.getString(R.string.import_progress, copied / 1e9, size / 1e9);
            percentText = Math.round(fraction * 100f) + "%";
            sizeText = sizeText.trim();
        }
        scene.invalidate();
    }

    @SuppressWarnings("deprecation")
    private void hideBars() {
        Window w = dialog.getWindow();
        if (w == null) return;
        if (Build.VERSION.SDK_INT >= 30) {
            w.setDecorFitsSystemWindows(false);
            WindowInsetsController c = w.getInsetsController();
            if (c != null) {
                c.hide(WindowInsets.Type.systemBars());
                c.setSystemBarsBehavior(WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
            }
            return;
        }
        w.getDecorView().setSystemUiVisibility(View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY | View.SYSTEM_UI_FLAG_FULLSCREEN
                | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN
                | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION | View.SYSTEM_UI_FLAG_LAYOUT_STABLE);
    }

    // the d-pad's pick is 0 (Batal / yes) or 1 (continue)
    private void activate(int choice) {
        if (!asking) {
            asking = true;
        } else {
            asking = false;
            if (choice == 0) onCancel.run();
        }
        scene.invalidate();
    }

    private final class Scene extends View {
        private final Paint picture = new Paint(Paint.ANTI_ALIAS_FLAG | Paint.FILTER_BITMAP_FLAG);
        private final Paint text = new Paint(Paint.ANTI_ALIAS_FLAG | Paint.SUBPIXEL_TEXT_FLAG | Paint.LINEAR_TEXT_FLAG);
        private final Paint fill = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Rect src = new Rect();
        private final RectF dst = new RectF();
        private final Bitmap bg, paint;
        private final boolean indonesian;
        private float scale = 1f, offX, offY;
        private int pressed = -1, focus = -1;

        Scene(Context c) {
            super(c);
            setFocusable(true);
            setFocusableInTouchMode(true);
            bg = load("street/bg_import.jpg");
            paint = load("street/import_fill.png");
            String lang = Locale.getDefault().getLanguage();
            indonesian = lang.equals("id") || lang.equals("in");
            try {
                text.setTypeface(Typeface.createFromAsset(c.getAssets(), "fonts/Roboto-Bold.ttf"));
            } catch (RuntimeException e) {
                text.setTypeface(Typeface.DEFAULT_BOLD);
            }
        }

        private Bitmap load(String name) {
            try (InputStream in = activity.getAssets().open(name)) {
                BitmapFactory.Options o = new BitmapFactory.Options();
                o.inScaled = false;
                return BitmapFactory.decodeStream(in, null, o);
            } catch (IOException | RuntimeException e) {
                return null;
            }
        }

        // one line, made smaller until it fits the room it has
        private void line(Canvas c, String t, float x, float y, float size, float room, int color, Paint.Align align) {
            text.setTextSize(size);
            while (text.measureText(t) > room && text.getTextSize() > 14f) text.setTextSize(text.getTextSize() - 0.5f);
            text.setColor(color);
            text.setTextAlign(align);
            c.drawText(t, x, y, text);
        }

        private void box(Canvas c, RectF r, float radius, int color) {
            fill.setStyle(Paint.Style.FILL);
            fill.setColor(color);
            c.drawRoundRect(r, radius, radius, fill);
        }

        @Override
        protected void onDraw(Canvas c) {
            float w = getWidth(), h = getHeight();
            scale = Math.max(w / DW, h / DH);
            offX = (w - DW * scale) / 2f;
            offY = (h - DH * scale) / 2f;
            c.save();
            c.translate(offX, offY);
            c.scale(scale, scale);
            if (bg != null) {
                dst.set(0f, 0f, DW, DH);
                c.drawBitmap(bg, null, dst, picture);
            }
            if (!indonesian) {
                dst.set(298f, 186f, 724f, 233f);
                box(c, dst, 10f, 0xFF0E0E0E);
                line(c, activity.getString(R.string.importing, "").trim(), 511f, 221f, 34f, 410f, 0xFFF2F2F2,
                        Paint.Align.CENTER);
                dst.set(744f, 434f, 832f, 472f);
                box(c, dst, 0f, 0xFFE6E2D6);
                line(c, activity.getString(android.R.string.cancel), 788f, 464f, 28f, 86f, 0xFF111111,
                        Paint.Align.CENTER);
            }
            if (asking) drawQuestion(c);
            else drawProgress(c);
            c.restore();
        }

        private void drawProgress(Canvas c) {
            if (paint != null) {
                float end = TRACK_X + fraction * TRACK_W;
                if (unknown) {
                    end = TRACK_X + 70f + (System.currentTimeMillis() % 1600) / 1600f * (TRACK_W - 90f);
                    postInvalidateOnAnimation();
                }
                float head = end - (END_X - HEAD_X);
                int cut = HEAD_X - FILL_X;
                if (!unknown && head > FILL_X) {
                    src.set(0, 0, cut, paint.getHeight());
                    dst.set(FILL_X, FILL_Y, head, FILL_Y + paint.getHeight());
                    c.drawBitmap(paint, src, dst, picture);
                }
                if (unknown || fraction > 0f) {
                    // near the start the head's left part is cut off, so no paint leaves the track
                    float left = Math.max(FILL_X, head);
                    src.set(cut + Math.round(left - head), 0, paint.getWidth(), paint.getHeight());
                    dst.set(left, FILL_Y, left + src.width(), FILL_Y + paint.getHeight());
                    c.drawBitmap(paint, src, dst, picture);
                }
            }
            line(c, sizeText, 305f, 366f, 28f, 600f, 0xFFF2F0E8, Paint.Align.LEFT);
            line(c, percentText, 1263f, 366f, 28f, 90f, 0xFFE8AA3E, Paint.Align.RIGHT);
            if (pressed == 0 || focus >= 0) ring(c, CANCEL, pressed == 0);
        }

        private void drawQuestion(Canvas c) {
            dst.set(296f, 258f, 1272f, 382f);
            box(c, dst, 12f, 0xFF1E1D1B);
            // the question on up to two or three lines
            text.setTextSize(27f);
            text.setColor(0xFFF2F0E8);
            text.setTextAlign(Paint.Align.CENTER);
            int from = 0;
            float y = 298f;
            while (from < question.length() && y < 380f) {
                int n = text.breakText(question, from, question.length(), true, 920f, null);
                if (from + n < question.length()) {
                    int space = question.lastIndexOf(' ', from + n);
                    if (space > from) n = space - from + 1;
                }
                c.drawText(question.substring(from, from + n).trim(), 784f, y, text);
                from += n;
                y += 34f;
            }
            dst.set(400f, 412f, 1100f, 496f);
            box(c, dst, 6f, 0xFFE6E2D6);
            box(c, YES, 14f, 0xFFE8AA3E);
            box(c, NO, 14f, 0xFF171717);
            line(c, activity.getString(R.string.yes_cancel).toUpperCase(Locale.getDefault()), YES.centerX(), 466f, 28f,
                    285f, 0xFF1C1708, Paint.Align.CENTER);
            line(c, activity.getString(R.string.continue_import).toUpperCase(Locale.getDefault()), NO.centerX(), 466f,
                    28f, 285f, 0xFFF2F2F2, Paint.Align.CENTER);
            if (pressed >= 0) ring(c, pressed == 0 ? YES : NO, true);
            else if (focus >= 0) ring(c, focus == 0 ? YES : NO, false);
        }

        private void ring(Canvas c, RectF r, boolean touched) {
            if (touched) {
                box(c, r, 12f, 0x40000000);
                return;
            }
            fill.setStyle(Paint.Style.STROKE);
            fill.setStrokeWidth(5f);
            fill.setColor(0xFFFFFFFF);
            c.drawRoundRect(r, 12f, 12f, fill);
        }

        private int hit(float px, float py) {
            float x = (px - offX) / scale, y = (py - offY) / scale;
            if (!asking) return CANCEL.contains(x, y) ? 0 : -1;
            return YES.contains(x, y) ? 0 : NO.contains(x, y) ? 1 : -1;
        }

        @Override
        public boolean onTouchEvent(MotionEvent e) {
            switch (e.getActionMasked()) {
                case MotionEvent.ACTION_DOWN:
                    pressed = hit(e.getX(), e.getY());
                    focus = -1;
                    break;
                case MotionEvent.ACTION_MOVE:
                    if (pressed >= 0 && hit(e.getX(), e.getY()) != pressed) pressed = -1;
                    break;
                case MotionEvent.ACTION_UP: {
                    int p = pressed;
                    pressed = -1;
                    if (p >= 0 && hit(e.getX(), e.getY()) == p) activate(p);
                    break;
                }
                case MotionEvent.ACTION_CANCEL:
                    pressed = -1;
                    break;
                default:
                    break;
            }
            invalidate();
            return true;
        }

        @Override
        public boolean onKeyDown(int keyCode, KeyEvent e) {
            switch (keyCode) {
                case KeyEvent.KEYCODE_DPAD_LEFT:
                    focus = 0;
                    break;
                case KeyEvent.KEYCODE_DPAD_RIGHT:
                    focus = asking ? 1 : 0;
                    break;
                case KeyEvent.KEYCODE_ENTER:
                case KeyEvent.KEYCODE_DPAD_CENTER:
                case KeyEvent.KEYCODE_BUTTON_A:
                    if (e.getRepeatCount() == 0) {
                        // a key press never cancels by accident: with nothing picked, the question keeps importing
                        activate(focus >= 0 ? focus : 1);
                        focus = -1;
                    }
                    break;
                default:
                    return super.onKeyDown(keyCode, e);
            }
            invalidate();
            return true;
        }
    }
}
