package Recomp.PrdnID.FifaStreet2;

import android.app.Activity;
import android.app.Dialog;
import android.content.ClipData;
import android.content.ClipboardManager;
import android.content.Context;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.RectF;
import android.graphics.Typeface;
import android.graphics.drawable.ColorDrawable;
import android.os.Build;
import android.text.Layout;
import android.text.StaticLayout;
import android.text.TextPaint;
import android.text.TextUtils;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.View;
import android.view.ViewGroup;
import android.view.Window;
import android.view.WindowInsets;
import android.view.WindowInsetsController;
import android.view.WindowManager;
import android.widget.Toast;

import java.io.IOException;
import java.io.InputStream;
import java.util.Locale;

// The storage-access and game-files dialogs in the FIFA Street 2 look of the user's mockup: a street wall with
// graffiti, a spiral-notebook page held by tape, a black path plate with a yellow "copy" tab, a yellow and a dark
// button. The picture (assets/street/bg_street.jpg) is the mockup with its words erased (tools/street_art.py); all the
// words are drawn here, so the strings stay translatable. Everything is laid out in the mockup's own 1493x672 grid and
// scaled to cover the screen, which makes it the same picture on any phone. The messages of the game import (failed, done, no space) use the same page in message mode (bg_message.jpg). The update and credits dialogs stay GlassDialog.
final class StreetDialog implements DialogHandle {
    private static final float DW = 1493f, DH = 672f;  // the mockup's size: all numbers below are in it

    // where the three things you can press are, in the mockup's grid: the copy tab, the yellow and the dark button
    private static final RectF[] PLATE = {
            new RectF(955f, 323f, 1070f, 362f),
            new RectF(413f, 491f, 735f, 546f),
            new RectF(767f, 489f, 1081f, 546f)};
    private static final float[] PLATE_R = {9f, 14f, 14f};
    // message mode (assets/street/bg_message.jpg, tools/message_art.py): the one yellow button sits in the middle
    private static final RectF MESSAGE_PLATE = new RectF(585f, 491f, 907f, 546f);

    private static final int INK = 0xFF0E0E0E;

    private final Activity activity;
    private final Dialog dialog;
    private final Scene scene;
    private Runnable onDismiss;
    private boolean dismissed;

    private CharSequence title = "";
    private CharSequence intro = "";
    private String path = "";
    private CharSequence copyLabel = "";
    private CharSequence copiedText = "";
    private CharSequence tail = "";
    private CharSequence label1 = "";
    private CharSequence label2 = "";
    private Runnable run1, run2;
    private String picture;
    private CharSequence message = "";
    private boolean messageMode;

    StreetDialog(Activity activity) {
        this.activity = activity;
        dialog = new Dialog(activity, android.R.style.Theme_DeviceDefault_NoActionBar);
        dialog.requestWindowFeature(Window.FEATURE_NO_TITLE);
        scene = new Scene(activity);
        dialog.setContentView(scene, new ViewGroup.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.MATCH_PARENT));
        dialog.setCancelable(false);
        dialog.setOnDismissListener(d -> {
            dismissed = true;
            if (onDismiss != null) onDismiss.run();
        });
        Window w = dialog.getWindow();
        if (w != null) {
            w.setBackgroundDrawable(new ColorDrawable(Color.BLACK));
            w.setLayout(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT);
            w.addFlags(WindowManager.LayoutParams.FLAG_FULLSCREEN | WindowManager.LayoutParams.FLAG_LAYOUT_IN_SCREEN
                    | WindowManager.LayoutParams.FLAG_LAYOUT_NO_LIMITS);
            if (Build.VERSION.SDK_INT >= 28) {
                WindowManager.LayoutParams lp = w.getAttributes();
                lp.layoutInDisplayCutoutMode = Build.VERSION.SDK_INT >= 30
                        ? WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_ALWAYS
                        : WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES;
                w.setAttributes(lp);
            }
        }
        // the dialog's window takes the focus and with it the bars come back: hidden again as it shows
        dialog.setOnShowListener(d -> {
            hideBars();
            scene.requestFocus();
        });
        scene.setOnSystemUiVisibilityChangeListener(visibility -> hideBars());
    }

    // ---- what the dialog says

    StreetDialog title(CharSequence t) {
        title = t;
        return this;
    }

    // the line or two above the path plate
    StreetDialog intro(CharSequence t) {
        intro = t;
        return this;
    }

    // the black plate with the folder path and its yellow "copy" tab
    StreetDialog path(String p, CharSequence copy, CharSequence copied) {
        path = p;
        copyLabel = copy;
        copiedText = copied;
        return this;
    }

    // the line or two under the path plate
    StreetDialog tail(CharSequence t) {
        tail = t;
        return this;
    }

    // the yellow button, on the left: closes the dialog first, then runs
    StreetDialog primary(CharSequence label, Runnable run) {
        label1 = label;
        run1 = run;
        return this;
    }

    // the dark button, on the right
    StreetDialog secondary(CharSequence label, Runnable run) {
        label2 = label;
        run2 = run;
        return this;
    }

    // a plain message (a failure, a success): the title, the text and one yellow button in the middle, no path plate
    StreetDialog message(CharSequence t) {
        message = t;
        messageMode = true;
        return this;
    }

    StreetDialog onDismiss(Runnable r) {
        onDismiss = r;
        return this;
    }

    // a finished picture of the whole dialog (words and all), used instead of the drawn words
    StreetDialog picture(String asset) {
        picture = asset;
        return this;
    }

    StreetDialog show() {
        scene.build();
        try {
            dialog.show();
        } catch (RuntimeException e) {
            // the activity is going away: nothing to show on
        }
        return this;
    }

    @Override
    public boolean isShowing() {
        return dialog.isShowing();
    }

    void dismiss() {
        if (dismissed) return;
        try {
            dialog.dismiss();
        } catch (RuntimeException e) {
            // already gone
        }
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

    private void copyPath() {
        ClipboardManager cm = (ClipboardManager) activity.getSystemService(Context.CLIPBOARD_SERVICE);
        if (cm != null) cm.setPrimaryClip(ClipData.newPlainText("path", path));
        Toast.makeText(activity, copiedText, Toast.LENGTH_SHORT).show();
    }

    // the rectangle of a plate in the grid, null when this dialog has no such plate
    private RectF plate(int i) {
        if (messageMode) return i == 1 ? MESSAGE_PLATE : null;
        return PLATE[i];
    }

    private void activate(int plate) {
        if (plate == 0) {
            copyPath();
            return;
        }
        Runnable r = plate == 1 ? run1 : run2;
        dismiss();
        if (r != null) r.run();
    }

    // ---- the picture and the words

    private final class Scene extends View {
        private final Paint picture = new Paint(Paint.ANTI_ALIAS_FLAG | Paint.FILTER_BITMAP_FLAG);
        private final Paint fill = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final RectF tmp = new RectF();
        private Bitmap bg;
        private Typeface bold, medium, marker;

        // the words, drawn in the grid
        private TextPaint titlePaint, pathPaint, copyPaint, label1Paint, label2Paint;
        private StaticLayout introLayout, tailLayout, messageLayout;
        private float introBase, tailBase, messageBase;
        private String pathText = "", copyText = "", titleText = "", label1Text = "", label2Text = "";

        private float scale = 1f, offX, offY;
        private int pressed = -1;  // the plate a finger is on
        private int focus = -1;    // the plate a d-pad or a keyboard has picked, shown only once one is used
        private boolean keyDown;

        Scene(Context c) {
            super(c);
            setFocusable(true);
            setFocusableInTouchMode(true);
        }

        private Typeface face(String file, Typeface fallback) {
            try {
                return Typeface.createFromAsset(activity.getAssets(), "fonts/" + file);
            } catch (RuntimeException e) {
                return fallback;
            }
        }

        private TextPaint paint(Typeface f, float size, int color) {
            TextPaint p = new TextPaint(Paint.ANTI_ALIAS_FLAG | Paint.SUBPIXEL_TEXT_FLAG | Paint.LINEAR_TEXT_FLAG);
            p.setTypeface(f);
            p.setTextSize(size);
            p.setColor(color);
            return p;
        }

        // a paragraph at the size the mockup has it, made smaller (down to 72%) when it needs more lines than it has room for
        private StaticLayout fit(CharSequence t, TextPaint p, float base, int width, int maxLines, float lineHeight) {
            float size = base;
            while (true) {
                p.setTextSize(size);
                Paint.FontMetrics fm = p.getFontMetrics();
                float extra = Math.max(0f, lineHeight * size / base - (fm.descent - fm.ascent));
                StaticLayout l = StaticLayout.Builder.obtain(t, 0, t.length(), p, width)
                        .setAlignment(Layout.Alignment.ALIGN_NORMAL)
                        .setIncludePad(false)
                        .setLineSpacing(extra, 1f)
                        .build();
                if (l.getLineCount() <= maxLines || size <= base * 0.72f) return l;
                size -= 0.5f;
            }
        }

        // the message: shrunk down to 72% to fit maxLines, cut with "..." at the end when it still does not
        private StaticLayout fitMessage(CharSequence t, TextPaint p, float base, int width, int maxLines, float lineHeight) {
            StaticLayout l = fit(t, p, base, width, maxLines, lineHeight);
            if (l.getLineCount() <= maxLines) return l;
            Paint.FontMetrics fm = p.getFontMetrics();
            float extra = Math.max(0f, lineHeight * p.getTextSize() / base - (fm.descent - fm.ascent));
            return StaticLayout.Builder.obtain(t, 0, t.length(), p, width)
                    .setAlignment(Layout.Alignment.ALIGN_NORMAL)
                    .setIncludePad(false)
                    .setLineSpacing(extra, 1f)
                    .setMaxLines(maxLines)
                    .setEllipsize(TextUtils.TruncateAt.END)
                    .build();
        }

        // a single line made narrower (down to 60%) until it is no wider than the room it has
        private void squeeze(TextPaint p, String t, float room) {
            float start = p.getTextSize(), size = start;
            while (p.measureText(t) > room && size > start * 0.6f) {
                size -= 0.5f;
                p.setTextSize(size);
            }
        }

        void build() {
            Typeface sans = Typeface.create("sans-serif", Typeface.BOLD);
            bold = face("Roboto-Bold.ttf", sans);
            medium = face("Roboto-Medium.ttf", Typeface.create("sans-serif-medium", Typeface.NORMAL));
            marker = face("ComicRelief-Bold.ttf", sans);
            if (bg == null) {
                try (InputStream in = activity.getAssets().open(StreetDialog.this.picture != null ? StreetDialog.this.picture
                        : messageMode ? "street/bg_message.jpg" : "street/bg_street.jpg")) {
                    bg = BitmapFactory.decodeStream(in);
                } catch (IOException | RuntimeException e) {
                    bg = null;  // drawn on a plain dark wall then
                }
            }

            // the title: a heavy hand-lettered marker, narrowed, with a little outline to thicken it
            titlePaint = paint(marker, 47f, INK);
            titlePaint.setStyle(Paint.Style.FILL_AND_STROKE);
            titlePaint.setStrokeWidth(2.2f);
            titlePaint.setStrokeJoin(Paint.Join.ROUND);
            titlePaint.setTextScaleX(0.89f);
            titlePaint.setTextAlign(Paint.Align.CENTER);
            String t = title.toString().toUpperCase(Locale.getDefault());
            float size = 47f;
            while (titlePaint.measureText(t) > 560f && size > 26f) {
                size -= 1f;
                titlePaint.setTextSize(size);
            }
            titleText = t;

            if (messageMode) {
                // the text sits between the title's spray line (row 245) and the button (row 485), centred there
                TextPaint mp = paint(bold, 27f, INK);
                messageLayout = fitMessage(message, mp, 27f, 600, 6, 36f);
                float top = 258f + Math.max(0f, (215f - messageLayout.getHeight()) / 2f);
                messageBase = top + messageLayout.getLineBaseline(0);
                label1Paint = paint(bold, 30.4f, 0xFF1C1708);
                label1Paint.setTextAlign(Paint.Align.CENTER);
                label1Text = label1.toString().toUpperCase(Locale.getDefault());
                squeeze(label1Paint, label1Text, 280f);
                return;
            }
            introLayout = fit(intro, paint(bold, 24.65f, INK), 24.65f, 575, 2, 31f);
            introBase = introLayout.getLineCount() > 1 ? 262f : 281f;
            tailLayout = fit(tail, paint(bold, 24.9f, INK), 24.9f, 600, 2, 32f);
            tailBase = tailLayout.getLineCount() > 1 ? 421.5f : 437.5f;

            pathPaint = paint(medium, 24.5f, 0xEBFFFFFF);
            pathText = TextUtils.ellipsize(path, pathPaint, 505f, TextUtils.TruncateAt.MIDDLE).toString();

            copyPaint = paint(bold, 22.3f, 0xFF1C1708);
            copyPaint.setTextAlign(Paint.Align.CENTER);
            copyText = copyLabel.toString();
            squeeze(copyPaint, copyText, 62f);

            label1Paint = paint(bold, 30.4f, 0xFF1C1708);
            label1Paint.setTextAlign(Paint.Align.CENTER);
            label2Paint = paint(bold, 30.3f, 0xFFF2F2F2);
            label2Paint.setTextAlign(Paint.Align.CENTER);
            label2Text = label2.toString().toUpperCase(Locale.getDefault());
            squeeze(label2Paint, label2Text, 250f);
            label1Text = label1.toString().toUpperCase(Locale.getDefault());
            squeeze(label1Paint, label1Text, 260f);
        }

        @Override
        protected void onDraw(Canvas c) {
            float w = getWidth(), h = getHeight();
            scale = Math.max(w / DW, h / DH);  // covers the screen, as a wallpaper does
            offX = (w - DW * scale) / 2f;
            offY = (h - DH * scale) / 2f;
            c.drawColor(0xFF15130F);
            c.save();
            c.translate(offX, offY);
            c.scale(scale, scale);
            if (bg != null) {
                tmp.set(0f, 0f, DW, DH);
                c.drawBitmap(bg, null, tmp, picture);
            }

            if (StreetDialog.this.picture == null) drawWords(c);
            drawTouch(c);
            c.restore();
        }

        private void drawWords(Canvas c) {
            if (messageMode) {
                c.drawText(titleText, 745.5f, 219.5f, titlePaint);
                drawParagraph(c, messageLayout, 423f, messageBase);
                c.drawText(label1Text, MESSAGE_PLATE.centerX(), 528.5f, label1Paint);
                return;
            }
            // the title
            c.drawText(titleText, 745.5f, 219.5f, titlePaint);
            // above the plate
            drawParagraph(c, introLayout, 411f, introBase);
            // the folder path and the copy tab's word
            c.drawText(pathText, 426f, 351f, pathPaint);
            c.drawText(copyText, 1032f, 351f, copyPaint);
            // under the plate
            drawParagraph(c, tailLayout, 411f, tailBase);
            // the buttons' words
            c.drawText(label1Text, 574f, 528.5f, label1Paint);
            c.drawText(label2Text, 924f, 528.5f, label2Paint);
        }

        private void drawTouch(Canvas c) {
            // a finger on a plate darkens the yellow ones and lightens the dark one
            if (pressed >= 0 && plate(pressed) != null) {
                fill.setStyle(Paint.Style.FILL);
                fill.setColor(pressed == 2 ? 0x30FFFFFF : 0x33000000);
                c.drawRoundRect(plate(pressed), PLATE_R[pressed], PLATE_R[pressed], fill);
            }
            // the plate a d-pad has picked gets a ring, white outside and dark inside so it shows on any of them
            if (focus >= 0 && plate(focus) != null) {
                fill.setStyle(Paint.Style.STROKE);
                tmp.set(plate(focus));
                tmp.inset(-6f, -6f);
                fill.setStrokeWidth(7f);
                fill.setColor(0xFFFFFFFF);
                c.drawRoundRect(tmp, PLATE_R[focus] + 6f, PLATE_R[focus] + 6f, fill);
                fill.setStrokeWidth(3f);
                fill.setColor(0xFF111111);
                c.drawRoundRect(tmp, PLATE_R[focus] + 6f, PLATE_R[focus] + 6f, fill);
            }
        }

        private void drawParagraph(Canvas c, StaticLayout l, float x, float baseline) {
            c.save();
            c.translate(x, baseline - l.getLineBaseline(0));
            l.draw(c);
            c.restore();
        }

        private int hit(float px, float py) {
            float x = (px - offX) / scale, y = (py - offY) / scale;
            // the copy tab is small: its grip is wider than it looks
            if (plate(0) != null) {
                tmp.set(plate(0));
                tmp.inset(-10f, -12f);
                if (tmp.contains(x, y)) return 0;
            }
            for (int i = 1; i < PLATE.length; i++) {
                if (plate(i) == null) continue;
                tmp.set(plate(i));
                tmp.inset(-4f, -4f);
                if (tmp.contains(x, y)) return i;
            }
            return -1;
        }

        @Override
        public boolean onTouchEvent(MotionEvent e) {
            switch (e.getActionMasked()) {
                case MotionEvent.ACTION_DOWN:
                    pressed = hit(e.getX(), e.getY());
                    focus = -1;
                    invalidate();
                    return true;
                case MotionEvent.ACTION_MOVE:
                    if (pressed >= 0 && hit(e.getX(), e.getY()) != pressed) {
                        pressed = -1;
                        invalidate();
                    }
                    return true;
                case MotionEvent.ACTION_UP: {
                    int p = pressed;
                    pressed = -1;
                    invalidate();
                    if (p >= 0 && hit(e.getX(), e.getY()) == p) activate(p);
                    return true;
                }
                case MotionEvent.ACTION_CANCEL:
                    pressed = -1;
                    invalidate();
                    return true;
                default:
                    return true;
            }
        }

        @Override
        public boolean onKeyDown(int keyCode, KeyEvent e) {
            if (messageMode) {
                switch (keyCode) {
                    case KeyEvent.KEYCODE_ENTER:
                    case KeyEvent.KEYCODE_NUMPAD_ENTER:
                    case KeyEvent.KEYCODE_DPAD_CENTER:
                    case KeyEvent.KEYCODE_BUTTON_A:
                    case KeyEvent.KEYCODE_BUTTON_B:
                    case KeyEvent.KEYCODE_BACK:
                        if (e.getRepeatCount() == 0) {
                            focus = 1;
                            keyDown = true;
                            pressed = 1;
                        }
                        invalidate();
                        return true;
                    default:
                        focus = 1;
                        invalidate();
                        return true;
                }
            }
            switch (keyCode) {
                case KeyEvent.KEYCODE_DPAD_LEFT:
                    focus = focus == 2 ? 1 : (focus < 0 ? 1 : focus);
                    break;
                case KeyEvent.KEYCODE_DPAD_RIGHT:
                    focus = focus == 1 ? 2 : (focus < 0 ? 1 : focus);
                    break;
                case KeyEvent.KEYCODE_DPAD_UP:
                    focus = focus >= 1 ? 0 : (focus < 0 ? 1 : focus);
                    break;
                case KeyEvent.KEYCODE_DPAD_DOWN:
                    focus = focus == 0 ? 1 : (focus < 0 ? 1 : focus);
                    break;
                case KeyEvent.KEYCODE_ENTER:
                case KeyEvent.KEYCODE_NUMPAD_ENTER:
                case KeyEvent.KEYCODE_DPAD_CENTER:
                case KeyEvent.KEYCODE_BUTTON_A:
                    if (e.getRepeatCount() == 0) {
                        if (focus < 0) focus = 1;
                        keyDown = true;
                        pressed = focus;
                    }
                    invalidate();
                    return true;
                default:
                    return super.onKeyDown(keyCode, e);
            }
            invalidate();
            return true;
        }

        @Override
        public boolean onKeyUp(int keyCode, KeyEvent e) {
            switch (keyCode) {
                case KeyEvent.KEYCODE_BUTTON_B:
                case KeyEvent.KEYCODE_BACK:
                    if (!messageMode) return super.onKeyUp(keyCode, e);
                    // fall through: in a message B and Back press the one button
                case KeyEvent.KEYCODE_ENTER:
                case KeyEvent.KEYCODE_NUMPAD_ENTER:
                case KeyEvent.KEYCODE_DPAD_CENTER:
                case KeyEvent.KEYCODE_BUTTON_A:
                    if (keyDown) {
                        keyDown = false;
                        int p = focus;
                        pressed = -1;
                        invalidate();
                        if (p >= 0) activate(p);
                    }
                    return true;
                default:
                    return super.onKeyUp(keyCode, e);
            }
        }
    }
}
