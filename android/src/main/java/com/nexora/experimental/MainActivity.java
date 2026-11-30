package com.nexora.experimental;

import android.app.Activity;
import android.app.ActivityManager;
import android.content.Intent;
import android.graphics.Color;
import android.graphics.Typeface;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.os.ParcelFileDescriptor;
import android.view.Gravity;
import android.view.View;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;

import java.io.IOException;

public class MainActivity extends Activity {

    private static final int REQUEST_GAME_FILE = 1001;

    private static final boolean NATIVE_LIBRARY_LOADED =
        loadNativeLibrary();

    private LinearLayout root;
    private TextView selectedFile;
    private TextView diagnostics;

    private final int background = Color.rgb(12, 13, 17);
    private final int surface = Color.rgb(25, 27, 34);
    private final int accent = Color.rgb(125, 105, 255);
    private final int primaryText = Color.rgb(240, 240, 246);
    private final int secondaryText = Color.rgb(155, 158, 174);

    private static boolean loadNativeLibrary() {
        try {
            System.loadLibrary("nexora_jni");
            return true;
        } catch (LinkageError | SecurityException error) {
            return false;
        }
    }

    private native String nativeInspectFile(int descriptor);

    @Override
    protected void onCreate(Bundle state) {
        super.onCreate(state);

        getWindow().setStatusBarColor(background);
        getWindow().setNavigationBarColor(background);

        buildInterface();
        updateDiagnostics();
    }

    private TextView text(String value, float size, int color) {
        TextView view = new TextView(this);
        view.setText(value);
        view.setTextSize(size);
        view.setTextColor(color);
        view.setPadding(0, 5, 0, 5);
        return view;
    }

    private void addSection(String heading, String description) {
        TextView title = text(heading, 17, primaryText);
        title.setTypeface(Typeface.DEFAULT, Typeface.BOLD);

        TextView body = text(description, 13, secondaryText);

        LinearLayout panel = new LinearLayout(this);
        panel.setOrientation(LinearLayout.VERTICAL);
        panel.setPadding(18, 15, 18, 15);
        panel.setBackgroundColor(surface);
        panel.addView(title);
        panel.addView(body);

        LinearLayout.LayoutParams params =
            new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT,
                LinearLayout.LayoutParams.WRAP_CONTENT
            );

        params.setMargins(0, 0, 0, 14);
        root.addView(panel, params);
    }

    private Button makeButton(String label, Runnable action) {
        Button button = new Button(this);
        button.setText(label);
        button.setTextColor(Color.WHITE);
        button.setAllCaps(false);
        button.setBackgroundTintList(
            android.content.res.ColorStateList.valueOf(accent)
        );

        button.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View view) {
                action.run();
            }
        });

        return button;
    }

    private void buildInterface() {
        ScrollView scroll = new ScrollView(this);
        scroll.setBackgroundColor(background);

        root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setPadding(22, 28, 22, 28);

        scroll.addView(root);
        setContentView(scroll);

        TextView brand = text("N E X O R A", 27, primaryText);
        brand.setTypeface(Typeface.DEFAULT, Typeface.BOLD);
        brand.setGravity(Gravity.CENTER);
        root.addView(brand);

        TextView version = text(
            "EXPERIMENTAL 0.1  |  ANDROID",
            11,
            accent
        );
        version.setGravity(Gravity.CENTER);
        version.setPadding(0, 4, 0, 24);
        root.addView(version);

        addSection(
            "NEXORA ENGINE",
            "Emulador Nintendo Switch especializado en " +
            "Snapdragon 8 Gen 1 / Adreno 730."
        );

        String nativeStatus = NATIVE_LIBRARY_LOADED
            ? "JNI: biblioteca nativa cargada correctamente."
            : "JNI: no se pudo cargar la biblioteca nativa.";

        addSection(
            "Estado del núcleo",
            "C++: módulos en desarrollo.\n" +
            "NCE: prototipo de traducción y ejecución nativa.\n" +
            nativeStatus + "\n" +
            "Ejecución de juegos: todavía no disponible."
        );

        TextView fileTitle = text("Biblioteca", 19, primaryText);
        fileTitle.setTypeface(Typeface.DEFAULT, Typeface.BOLD);
        fileTitle.setPadding(0, 8, 0, 8);
        root.addView(fileTitle);

        root.addView(makeButton(
            "Seleccionar juego o archivo",
            new Runnable() {
                @Override
                public void run() {
                    openFilePicker();
                }
            }
        ));

        selectedFile = text(
            "Ningún archivo seleccionado.",
            12,
            secondaryText
        );
        selectedFile.setPadding(0, 12, 0, 20);
        root.addView(selectedFile);

        TextView diagnosticTitle = text(
            "Diagnóstico del dispositivo",
            19,
            primaryText
        );
        diagnosticTitle.setTypeface(Typeface.DEFAULT, Typeface.BOLD);
        diagnosticTitle.setPadding(0, 12, 0, 8);
        root.addView(diagnosticTitle);

        diagnostics = text("", 13, secondaryText);
        diagnostics.setBackgroundColor(surface);
        diagnostics.setPadding(16, 16, 16, 16);
        root.addView(diagnostics);

        root.addView(makeButton(
            "Actualizar diagnóstico",
            new Runnable() {
                @Override
                public void run() {
                    updateDiagnostics();
                }
            }
        ));

        TextView footer = text(
            "NEXORA  |  Experimental build\n" +
            "Una plataforma en desarrollo.",
            11,
            secondaryText
        );
        footer.setGravity(Gravity.CENTER);
        footer.setPadding(0, 28, 0, 12);
        root.addView(footer);
    }

    private void openFilePicker() {
        Intent intent = new Intent(Intent.ACTION_OPEN_DOCUMENT);
        intent.addCategory(Intent.CATEGORY_OPENABLE);
        intent.setType("*/*");

        intent.putExtra(
            Intent.EXTRA_MIME_TYPES,
            new String[] {
                "application/octet-stream",
                "application/x-nsp",
                "application/x-xci"
            }
        );

        intent.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
        intent.addFlags(Intent.FLAG_GRANT_PERSISTABLE_URI_PERMISSION);

        startActivityForResult(intent, REQUEST_GAME_FILE);
    }

    @Override
    protected void onActivityResult(
        int requestCode,
        int resultCode,
        Intent data
    ) {
        super.onActivityResult(requestCode, resultCode, data);

        if (requestCode != REQUEST_GAME_FILE ||
            resultCode != RESULT_OK ||
            data == null ||
            data.getData() == null) {
            return;
        }

        Uri uri = data.getData();

        try {
            getContentResolver().takePersistableUriPermission(
                uri,
                Intent.FLAG_GRANT_READ_URI_PERMISSION
            );
        } catch (Exception ignored) {
            // Algunos proveedores no permiten permisos persistentes.
        }

        String displayName = uri.getLastPathSegment();

        if (displayName == null || displayName.isEmpty()) {
            displayName = uri.toString();
        }

        if (!NATIVE_LIBRARY_LOADED) {
            selectedFile.setText(
                "Archivo: " + displayName +
                "\n\nError: la biblioteca JNI no está disponible."
            );
            return;
        }

        selectedFile.setText(
            "Archivo: " + displayName +
            "\n\nInspeccionando archivo..."
        );

        ParcelFileDescriptor pfd = null;
        int descriptor = -1;

        try {
            pfd = getContentResolver().openFileDescriptor(uri, "r");

            if (pfd == null) {
                throw new IOException(
                    "El proveedor no devolvió un descriptor."
                );
            }

            descriptor = pfd.detachFd();
            pfd.close();
            pfd = null;

            String report = nativeInspectFile(descriptor);

            // JNI recibe y cierra el descriptor original.
            descriptor = -1;

            selectedFile.setText(
                "Archivo: " + displayName +
                "\n\n" + report
            );

        } catch (Exception | LinkageError error) {
            selectedFile.setText(
                "Archivo: " + displayName +
                "\n\nError durante la inspección:\n" +
                error.getClass().getSimpleName() +
                ": " + String.valueOf(error.getMessage())
            );

        } finally {
            if (pfd != null) {
                try {
                    pfd.close();
                } catch (IOException ignored) {
                }
            }

            if (descriptor >= 0) {
                try {
                    ParcelFileDescriptor.adoptFd(descriptor).close();
                } catch (Exception ignored) {
                }
            }
        }
    }

    private void updateDiagnostics() {
        ActivityManager manager =
            (ActivityManager) getSystemService(ACTIVITY_SERVICE);

        ActivityManager.MemoryInfo memory =
            new ActivityManager.MemoryInfo();

        manager.getMemoryInfo(memory);

        Runtime runtime = Runtime.getRuntime();

        long maxHeap = runtime.maxMemory() / (1024 * 1024);
        long usedHeap =
            (runtime.totalMemory() - runtime.freeMemory()) /
            (1024 * 1024);

        long availableRam = memory.availMem / (1024 * 1024);
        long totalRam = memory.totalMem / (1024 * 1024);

        StringBuilder info = new StringBuilder();

        info.append("Modelo: ")
            .append(Build.MODEL)
            .append("\n");

        info.append("Fabricante: ")
            .append(Build.MANUFACTURER)
            .append("\n");

        info.append("Android: ")
            .append(Build.VERSION.RELEASE)
            .append(" (API ")
            .append(Build.VERSION.SDK_INT)
            .append(")\n");

        info.append("Arquitectura: ")
            .append(Build.SUPPORTED_ABIS[0])
            .append("\n");

        info.append("Proceso 64-bit: ")
            .append(android.os.Process.is64Bit() ? "Sí" : "No")
            .append("\n\n");

        info.append("RAM total del sistema: ")
            .append(totalRam)
            .append(" MB\n");

        info.append("RAM disponible del sistema: ")
            .append(availableRam)
            .append(" MB\n");

        info.append("Heap máximo de la app: ")
            .append(maxHeap)
            .append(" MB\n");

        info.append("Heap utilizado por la app: ")
            .append(usedHeap)
            .append(" MB\n\n");

        info.append("JNI: ")
            .append(NATIVE_LIBRARY_LOADED ? "Activo" : "No disponible")
            .append("\n");

        info.append("Inspección C++: ")
            .append(NATIVE_LIBRARY_LOADED ? "Disponible" : "Inactiva");

        diagnostics.setText(info.toString());
    }
}
