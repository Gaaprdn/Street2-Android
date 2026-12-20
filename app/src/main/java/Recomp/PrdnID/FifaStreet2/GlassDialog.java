package Recomp.PrdnID.FifaStreet2;

import android.app.Activity;
import android.app.Dialog;
import android.content.ClipData;
import android.content.ClipboardManager;
import android.content.Context;
import android.graphics.BlurMaskFilter;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.LinearGradient;
import android.graphics.Paint;
import android.graphics.RadialGradient;
import android.graphics.RectF;
import android.graphics.Shader;
import android.graphics.Typeface;
import android.graphics.drawable.ColorDrawable;
import android.graphics.drawable.GradientDrawable;
import android.graphics.drawable.StateListDrawable;
import android.os.Build;
import android.text.TextUtils;
import android.view.Gravity;
import android.view.DisplayCutout;
import android.view.View;
import android.view.WindowInsets;
import android.view.WindowInsetsController;
import android.view.ViewGroup;
import android.view.Window;
import android.view.WindowManager;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;
import android.widget.Toast;

// The app's dialogs in a "liquid glass" look: a frosted translucent card with a bright rim over a dark, softly lit
// backdrop, pill buttons, an amber progress capsule. Replaces AlertDialog so every dialog (storage access, game import,
// updates, credits) looks the same. The card is drawn, not blurred: Android gives a dialog no blur of its own card.
final class GlassDialog implements DialogHandle {
    private final Activity activity;
    private final Dialog dialog;
    private final float dp;
    private final LinearLayout card;
    private final FrameLayout root;
    private final LinearLayout body;
    private final LinearLayout actions;
    private final LinearLayout actionsBar;
    private TextView titleView;
    private Runnable onDismiss;
    private boolean dismissed;

    GlassDialog(Activity activity, int maxWidthDp) {
        this.activity = activity;
        dp = activity.getResources().getDisplayMetrics().density;
        dialog = new Dialog(activity, android.R.style.Theme_DeviceDefault_NoActionBar);
        dialog.requestWindowFeature(Window.FEATURE_NO_TITLE);

        root = new FrameLayout(activity);
        root.setBackground(new Backdrop(activity));
        root.setPadding(px(24), px(12), px(24), px(12));
        // the window runs under the notch and the bars; the card keeps clear of them
        root.setOnApplyWindowInsetsListener((v, insets) -> {
            int l = 0, t = 0, r = 0, b = 0;
            DisplayCutout cut = Build.VERSION.SDK_INT >= 28 ? insets.getDisplayCutout() : null;
            if (cut != null) {
                l = cut.getSafeInsetLeft();
                t = cut.getSafeInsetTop();
                r = cut.getSafeInsetRight();
                b = cut.getSafeInsetBottom();
            }
            v.setPadding(px(24) + l, px(12) + t, px(24) + r, px(12) + b);
            return insets;
        });

        final int maxWidthPx = px(maxWidthDp);
        card = new LinearLayout(activity) {
            @Override
            protected void onMeasure(int wSpec, int hSpec) {
                int w = MeasureSpec.getSize(wSpec);
                super.onMeasure(MeasureSpec.makeMeasureSpec(Math.min(w, maxWidthPx), MeasureSpec.EXACTLY), hSpec);
            }
        };
        card.setOrientation(LinearLayout.VERTICAL);
        card.setBackground(glass(24, new int[] {0x2AFFFFFF, 0x10FFFFFF, 0x1CFFFFFF}, 0x47FFFFFF));
        card.setElevation(px(18));
        card.setClipToOutline(true);
        FrameLayout.LayoutParams cp = new FrameLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.WRAP_CONTENT, Gravity.CENTER);
        root.addView(card, cp);

        titleView = new TextView(activity);
        titleView.setTextColor(Color.WHITE);
        titleView.setTextSize(21);
        titleView.setTypeface(Typeface.create("sans-serif-medium", Typeface.NORMAL));
        titleView.setShadowLayer(px(7), 0, px(1), 0x73B9D7FF);
        titleView.setPadding(px(24), px(12), px(24), px(9));
        GradientDrawable head = new GradientDrawable(GradientDrawable.Orientation.TOP_BOTTOM,
                new int[] {0x17FFFFFF, 0x00FFFFFF});
        titleView.setBackground(head);
        card.addView(titleView, new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.WRAP_CONTENT));
        card.addView(rule(0x21FFFFFF));

        body = new LinearLayout(activity);
        body.setOrientation(LinearLayout.VERTICAL);
        body.setPadding(px(24), px(12), px(24), px(8));
        // the body scrolls when the screen is too short for it (a landscape phone): the buttons below stay in view
        ScrollView scroll = new ScrollView(activity);
        scroll.setOverScrollMode(View.OVER_SCROLL_NEVER);
        scroll.setVerticalScrollBarEnabled(false);
        scroll.addView(body, new ViewGroup.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.WRAP_CONTENT));
        card.addView(scroll, new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, 0, 1f));

        actionsBar = new LinearLayout(activity);
        actionsBar.setOrientation(LinearLayout.VERTICAL);
        actionsBar.setVisibility(View.GONE);
        actionsBar.addView(rule(0x1AFFFFFF));
        actions = new LinearLayout(activity);
        actions.setOrientation(LinearLayout.HORIZONTAL);
        actions.setPadding(px(24), px(10), px(24), px(12));
        actions.setBackgroundColor(0x0AFFFFFF);
        actionsBar.addView(actions);
        card.addView(actionsBar);

        dialog.setContentView(root);
        dialog.setCancelable(false);
        dialog.setOnDismissListener(d -> {
            dismissed = true;
            if (onDismiss != null) onDismiss.run();
        });
        Window w = dialog.getWindow();
        if (w != null) {
            w.setBackgroundDrawable(new ColorDrawable(Color.TRANSPARENT));
            w.setLayout(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT);
            w.addFlags(WindowManager.LayoutParams.FLAG_FULLSCREEN | WindowManager.LayoutParams.FLAG_LAYOUT_IN_SCREEN
                    | WindowManager.LayoutParams.FLAG_LAYOUT_NO_LIMITS);
            if (Build.VERSION.SDK_INT >= 28) {
                WindowManager.LayoutParams lp = w.getAttributes();
                // ALWAYS (Android 11): under the notch on every edge, not only the short ones
                lp.layoutInDisplayCutoutMode = Build.VERSION.SDK_INT >= 30
                        ? WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_ALWAYS
                        : WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES;
                w.setAttributes(lp);
            }
        }
        // the dialog's window takes the focus and with it the bars come back: hidden again as it shows
        dialog.setOnShowListener(d -> hideBars());
        root.setOnSystemUiVisibilityChangeListener(visibility -> hideBars());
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

    GlassDialog title(CharSequence text) {
        titleView.setText(text);
        return this;
    }

    GlassDialog message(CharSequence text) {
        body.addView(messageView(text));
        return this;
    }

    // a rounded box with a folder path and a "copy" text button
    GlassDialog pathPill(String path, String copyLabel, String copiedText) {
        LinearLayout pill = new LinearLayout(activity);
        pill.setOrientation(LinearLayout.HORIZONTAL);
        pill.setGravity(Gravity.CENTER_VERTICAL);
        GradientDrawable bg = new GradientDrawable();
        bg.setColor(0x610A0E18);
        bg.setCornerRadius(px(999));
        bg.setStroke(Math.max(1, px(1)), 0x2BFFFFFF);
        pill.setBackground(bg);
        pill.setPadding(px(16), px(4), px(6), px(4));
        TextView text = new TextView(activity);
        text.setText(path);
        text.setTextColor(0xD9FFFFFF);
        text.setTextSize(13);
        text.setTypeface(Typeface.MONOSPACE);
        text.setSingleLine(true);
        text.setEllipsize(TextUtils.TruncateAt.MIDDLE);
        pill.addView(text, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));
        TextView copy = new TextView(activity);
        copy.setText(copyLabel);
        copy.setTextColor(0xB3FFFFFF);
        copy.setTextSize(12);
        copy.setPadding(px(12), px(8), px(12), px(8));
        copy.setFocusable(true);
        copy.setClickable(true);
        copy.setOnClickListener(v -> {
            ClipboardManager cm = (ClipboardManager) activity.getSystemService(Context.CLIPBOARD_SERVICE);
            if (cm != null) cm.setPrimaryClip(ClipData.newPlainText("path", path));
            Toast.makeText(activity, copiedText, Toast.LENGTH_SHORT).show();
        });
        pill.addView(copy);
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.WRAP_CONTENT);
        lp.topMargin = px(4);
        lp.bottomMargin = px(14);
        body.addView(pill, lp);
        return this;
    }

    // any view into the body
    GlassDialog content(View v) {
        body.addView(v);
        return this;
    }

    // a pill button in the row under the body: closes the dialog first, then runs
    GlassDialog button(CharSequence label, boolean danger, Runnable run) {
        return button(label, danger, false, run);
    }

    GlassDialog button(CharSequence label, boolean danger, boolean keepOpen, Runnable run) {
        actions.addView(pill(label, danger, keepOpen, run, true), rowParams(actions.getChildCount() > 0));
        actionsBar.setVisibility(View.VISIBLE);
        return this;
    }

    // buttons in the body itself (the confirmation of a cancel), side by side
    LinearLayout buttonRow() {
        LinearLayout row = new LinearLayout(activity);
        row.setOrientation(LinearLayout.HORIZONTAL);
        return row;
    }

    void addTo(LinearLayout row, CharSequence label, boolean danger, boolean keepOpen, Runnable run) {
        row.addView(pill(label, danger, keepOpen, run, true), rowParams(row.getChildCount() > 0));
    }

    GlassDialog cancelable(boolean yes) {
        dialog.setCancelable(yes);
        return this;
    }

    GlassDialog onDismiss(Runnable r) {
        onDismiss = r;
        return this;
    }

    GlassDialog keepScreenOn() {
        Window w = dialog.getWindow();
        if (w != null) w.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        return this;
    }

    // the bottom bar of buttons shown or hidden, for the dialog that swaps its buttons for a question
    void actionsVisible(boolean visible) {
        actionsBar.setVisibility(visible && actions.getChildCount() > 0 ? View.VISIBLE : View.GONE);
    }

    GlassDialog show() {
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

    // ---- pieces

    TextView messageView(CharSequence text) {
        TextView t = new TextView(activity);
        t.setText(text);
        t.setTextColor(0xE6FFFFFF);
        t.setTextSize(14.5f);
        t.setLineSpacing(0, 1.18f);
        t.setPadding(0, 0, 0, px(12));
        return t;
    }

    private LinearLayout.LayoutParams rowParams(boolean gap) {
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(0, px(42), 1f);
        if (gap) lp.leftMargin = px(14);
        return lp;
    }

    private View pill(CharSequence label, boolean danger, boolean keepOpen, Runnable run, boolean fill) {
        TextView b = new TextView(activity);
        b.setText(label);
        b.setTextColor(Color.WHITE);
        b.setTextSize(14.5f);
        b.setTypeface(Typeface.create("sans-serif-medium", Typeface.NORMAL));
        b.setGravity(Gravity.CENTER);
        b.setSingleLine(true);
        b.setEllipsize(TextUtils.TruncateAt.END);
        b.setPadding(px(16), 0, px(16), 0);
        b.setFocusable(true);
        b.setClickable(true);
        int[] idle = danger ? new int[] {0x6BF87171, 0x2EDC2626, 0x47EF4444} : new int[] {0x57FFFFFF, 0x1AFFFFFF, 0x30FFFFFF};
        int[] lit = danger ? new int[] {0x8CFCA5A5, 0x4DF87171, 0x66F87171} : new int[] {0x80FFFFFF, 0x38FFFFFF, 0x52FFFFFF};
        int rim = danger ? 0x7AFCA5A5 : 0x66FFFFFF;
        StateListDrawable states = new StateListDrawable();
        states.addState(new int[] {android.R.attr.state_pressed}, glass(999, lit, 0xCCFFFFFF));
        states.addState(new int[] {android.R.attr.state_focused}, glass(999, lit, 0xCCFFFFFF));
        states.addState(new int[] {}, glass(999, idle, rim));
        b.setBackground(states);
        b.setOnClickListener(v -> {
            if (!keepOpen) dismiss();
            if (run != null) run.run();
        });
        return b;
    }

    private View rule(int color) {
        View v = new View(activity);
        v.setBackgroundColor(color);
        v.setLayoutParams(new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, Math.max(1, px(1))));
        return v;
    }

    private GradientDrawable glass(int radiusDp, int[] colors, int rim) {
        GradientDrawable g = new GradientDrawable(GradientDrawable.Orientation.TL_BR, colors);
        if (colors.length == 3 && radiusDp == 999) g.setOrientation(GradientDrawable.Orientation.TOP_BOTTOM);
        g.setCornerRadius(px(radiusDp));
        g.setStroke(Math.max(1, px(1)), rim);
        return g;
    }

    private int px(int dpValue) {
        return Math.round(dpValue * dp);
    }

    // ---- the dark backdrop with three soft lights (blue, amber, violet), as the mockups have it

    private static final class Backdrop extends ColorDrawable {
        private final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final float dp;

        Backdrop(Context c) {
            super(0xFF0A0D18);
            dp = c.getResources().getDisplayMetrics().density;
        }

        @Override
        public void draw(Canvas canvas) {
            float w = getBounds().width(), h = getBounds().height();
            paint.setShader(new LinearGradient(0, 0, w, h, new int[] {0xFF0B1020, 0xFF0F1019, 0xFF140F14}, null,
                    Shader.TileMode.CLAMP));
            canvas.drawRect(getBounds(), paint);
            orb(canvas, w * 0.22f, h * 0.24f, 230 * dp, 0x524A80FF);
            orb(canvas, w * 0.80f, h * 0.80f, 220 * dp, 0x3DF5B027);
            orb(canvas, w * 0.52f, h * 0.55f, 170 * dp, 0x478A56E2);
        }

        private void orb(Canvas c, float x, float y, float r, int color) {
            paint.setShader(new RadialGradient(x, y, r, color, color & 0x00FFFFFF, Shader.TileMode.CLAMP));
            c.drawCircle(x, y, r, paint);
        }
    }

    // ---- the amber capsule: frosted track, glossy gold fill with a glow; indeterminate slides a segment along

    static final class Progress extends View {
        private final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Paint glow = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final RectF rect = new RectF();
        private final float dp;
        private float fraction;
        private boolean indeterminate;

        Progress(Context c) {
            super(c);
            dp = c.getResources().getDisplayMetrics().density;
            setLayerType(LAYER_TYPE_SOFTWARE, null);  // the blurred glow needs it
            glow.setMaskFilter(new BlurMaskFilter(7 * dp, BlurMaskFilter.Blur.NORMAL));
            glow.setColor(0xA6FFC107);
        }

        void set(float f, boolean unknown) {
            fraction = Math.max(0f, Math.min(1f, f));
            indeterminate = unknown;
            invalidate();
        }

        @Override
        protected void onMeasure(int wSpec, int hSpec) {
            setMeasuredDimension(MeasureSpec.getSize(wSpec), Math.round(22 * dp));
        }

        @Override
        protected void onDraw(Canvas c) {
            float w = getWidth(), h = getHeight(), r = h / 2f;
            // track
            rect.set(dp * 0.5f, dp * 0.5f, w - dp * 0.5f, h - dp * 0.5f);
            paint.setShader(new LinearGradient(0, 0, 0, h, 0x940F1320, 0x1CFFFFFF, Shader.TileMode.CLAMP));
            paint.setStyle(Paint.Style.FILL);
            c.drawRoundRect(rect, r, r, paint);
            paint.setShader(null);
            paint.setStyle(Paint.Style.STROKE);
            paint.setStrokeWidth(dp);
            paint.setColor(0x3DFFFFFF);
            c.drawRoundRect(rect, r, r, paint);
            // fill
            float pad = 2 * dp, inner = w - pad * 2;
            float left = pad, right;
            if (indeterminate) {
                float t = (System.currentTimeMillis() % 1400) / 1400f;
                float seg = inner * 0.3f;
                left = pad + (inner + seg) * t - seg;
                right = left + seg;
                left = Math.max(left, pad);
                right = Math.min(right, pad + inner);
                postInvalidateOnAnimation();
            } else {
                right = pad + Math.max(h - pad * 2, inner * fraction);
                if (fraction <= 0f) right = left;
            }
            if (right - left < 1f) return;
            rect.set(left, pad, right, h - pad);
            float fr = rect.height() / 2f;
            c.drawRoundRect(rect, fr, fr, glow);
            paint.setStyle(Paint.Style.FILL);
            paint.setShader(new LinearGradient(0, rect.top, 0, rect.bottom,
                    new int[] {0xFFFFE066, 0xFFFFC107, 0xFFF59E0B, 0xFFFBBF24}, new float[] {0f, 0.45f, 0.85f, 1f},
                    Shader.TileMode.CLAMP));
            c.drawRoundRect(rect, fr, fr, paint);
            paint.setShader(null);
            // gloss along the top edge
            paint.setColor(0x80FFFFFF);
            RectF gloss = new RectF(rect.left + fr * 0.6f, rect.top + dp * 1.2f, rect.right - fr * 0.6f,
                    rect.top + dp * 1.2f + Math.max(dp, rect.height() * 0.22f));
            if (gloss.width() > 0) c.drawRoundRect(gloss, dp, dp, paint);
        }
    }
}
