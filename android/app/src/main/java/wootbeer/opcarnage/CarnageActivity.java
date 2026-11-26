package wootbeer.opcarnage;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.ActivityNotFoundException;
import android.content.DialogInterface;
import android.content.Intent;
import android.database.Cursor;
import android.graphics.Color;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.os.Process;
import android.provider.DocumentsContract;
import android.util.TypedValue;
import android.view.Display;
import android.view.Gravity;
import android.view.View;
import android.view.WindowManager;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.ProgressBar;
import android.widget.TextView;

import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;

/**
 * Asks for the player's own Operation Carnage files on first launch, copies them into the
 * app's private storage, then runs the game in a {@link CarnageView}.
 */
public class CarnageActivity extends Activity {
	// The game files, as the DOS game has them
	private static final String[] DATA_FILES = {
			"RESOURCE.1", "RESOURCE.2", "RESOURCE.3", "RESOURCE.4", "RESOURCE.5", "RESOURCE.6",
			"RESOURCE.7", "RESOURCE.DES", "CONFIG.DAT", "HIGH.SCR"};
	private static final int REQUEST_OPEN_DATA_FOLDER = 4242;

	private CarnageView carnageView;

	/** The game runs once per process; its logs are rotated once, at its start. */
	private static boolean runStarted;

	@Override
	protected void onCreate(Bundle savedInstanceState) {
		super.onCreate(savedInstanceState);
		boolean lastRunCrashed = false;
		if (!runStarted) {
			runStarted = true;
			lastRunCrashed = LogFiles.startRun(this);
			LogFiles.catchJavaCrashes(getApplicationContext());
		}
		setImmersive();
		if (!haveData()) {
			showDataPicker(null);
		} else if (lastRunCrashed) {
			offerLogAfterCrash();
		} else {
			launchGame();
		}
	}

	/**
	 * Asks whether to share the log of the run that crashed, before the game starts again, so a
	 * game that crashes at once still lets the player share its log.
	 */
	private void offerLogAfterCrash() {
		new AlertDialog.Builder(this, android.R.style.Theme_DeviceDefault_Dialog_Alert)
				.setTitle("The game closed unexpectedly")
				.setMessage("Share its log to help fix the problem? It has your device's model, its "
						+ "graphics driver and the game's messages, nothing personal.\n\n"
						+ "You can share it later too: Share log in the settings, or long-press the app icon.")
				.setPositiveButton("Share", new DialogInterface.OnClickListener() {
					@Override
					public void onClick(DialogInterface dialog, int which) {
						shareLog();
					}
				})
				.setNegativeButton("Not now", null)
				.setOnDismissListener(new DialogInterface.OnDismissListener() {
					@Override
					public void onDismiss(DialogInterface dialog) {
						if (carnageView == null) {
							launchGame();
						}
					}
				})
				.show();
	}

	/** Called from native code (Share log in the settings), and after a crash. */
	@SuppressWarnings("unused")
	public void shareLog() {
		runOnUiThread(new Runnable() {
			@Override
			public void run() {
				Intent share = LogFiles.shareIntent(CarnageActivity.this);
				if (share == null) {
					return;
				}
				try {
					startActivity(share);
				} catch (ActivityNotFoundException e) {
					android.util.Log.e("Carnage", "Nothing to share the log with", e);
				}
			}
		});
	}

	private boolean haveData() {
		for (String name : DATA_FILES) {
			if (!new File(getFilesDir(), name).exists()) {
				return false;
			}
		}
		return true;
	}

	private void launchGame() {
		carnageView = new CarnageView(this);
		setContentView(carnageView);
		carnageView.requestFocus();
		getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
	}

	// ---- the phone's own audio output, so the sound's buffers are never smaller ----

	int audioRate() {
		return audioProperty(android.media.AudioManager.PROPERTY_OUTPUT_SAMPLE_RATE);
	}

	int audioFrames() {
		return audioProperty(android.media.AudioManager.PROPERTY_OUTPUT_FRAMES_PER_BUFFER);
	}

	private int audioProperty(String name) {
		try {
			android.media.AudioManager am = (android.media.AudioManager) getSystemService(AUDIO_SERVICE);
			String value = am != null ? am.getProperty(name) : null;
			return value != null ? Integer.parseInt(value) : 0;
		} catch (Exception e) {
			return 0;
		}
	}

	// ---- Screen rate ----

	/** The refresh rates this screen can run at, at its current resolution, lowest first. */
	int[] refreshRates() {
		java.util.TreeSet<Integer> set = new java.util.TreeSet<>();
		if (Build.VERSION.SDK_INT >= 23) {
			Display d = getWindowManager().getDefaultDisplay();
			Display.Mode cur = d.getMode();
			for (Display.Mode m : d.getSupportedModes()) {
				if (m.getPhysicalWidth() == cur.getPhysicalWidth() && m.getPhysicalHeight() == cur.getPhysicalHeight()) {
					set.add(Math.round(m.getRefreshRate()));
				}
			}
		}
		int[] out = new int[set.size()];
		int i = 0;
		for (int hz : set) {
			out[i++] = hz;
		}
		return out;
	}

	/** Called from native code: ask for the screen mode nearest hz at this resolution, or 0 to let the system pick. */
	@SuppressWarnings("unused")
	public void setRefreshRate(final int hz) {
		if (Build.VERSION.SDK_INT < 23) {
			return;
		}
		runOnUiThread(new Runnable() {
			@Override
			public void run() {
				Display d = getWindowManager().getDefaultDisplay();
				int id = 0;
				if (hz > 0) {
					Display.Mode cur = d.getMode();
					float best = Float.MAX_VALUE;
					for (Display.Mode m : d.getSupportedModes()) {
						float off = Math.abs(m.getRefreshRate() - hz);
						if (m.getPhysicalWidth() == cur.getPhysicalWidth()
								&& m.getPhysicalHeight() == cur.getPhysicalHeight() && off < best) {
							best = off;
							id = m.getModeId();
						}
					}
				}
				WindowManager.LayoutParams lp = getWindow().getAttributes();
				if (lp.preferredDisplayModeId != id) {
					lp.preferredDisplayModeId = id;
					getWindow().setAttributes(lp);
				}
			}
		});
	}

	/** Called from native code when the player picks Exit to DOS or Quit. */
	@SuppressWarnings("unused")
	public void gameFinished() {
		runOnUiThread(new Runnable() {
			@Override
			public void run() {
				LogFiles.markNotRunning(CarnageActivity.this);
				finishAndRemoveTask();
				// the game can't be started twice in one process
				Process.killProcess(Process.myPid());
			}
		});
	}

	// ---- picking the game files (Storage Access Framework) ----

	private void showDataPicker(String error) {
		LinearLayout layout = new LinearLayout(this);
		layout.setOrientation(LinearLayout.VERTICAL);
		layout.setGravity(Gravity.CENTER);
		layout.setBackgroundColor(Color.BLACK);
		int pad = dp(24);
		layout.setPadding(pad, pad, pad, pad);

		TextView title = new TextView(this);
		title.setText("Operation Carnage game files needed");
		title.setTextColor(Color.WHITE);
		title.setTextSize(22);
		title.setGravity(Gravity.CENTER);
		layout.addView(title);

		TextView message = new TextView(this);
		message.setText("Select the folder with your own copy of Operation Carnage.\n"
				+ "It needs RESOURCE.1 to RESOURCE.7, RESOURCE.DES, CONFIG.DAT and HIGH.SCR.");
		message.setTextColor(Color.LTGRAY);
		message.setGravity(Gravity.CENTER);
		message.setPadding(0, dp(16), 0, dp(16));
		layout.addView(message);

		if (error != null) {
			TextView text = new TextView(this);
			text.setText(error);
			text.setTextColor(Color.rgb(255, 120, 120));
			text.setGravity(Gravity.CENTER);
			text.setPadding(0, 0, 0, dp(16));
			layout.addView(text);
		}

		Button choose = new Button(this);
		choose.setText("Choose Folder");
		choose.setOnClickListener(new View.OnClickListener() {
			@Override
			public void onClick(View v) {
				openFolderPicker();
			}
		});
		layout.addView(choose);

		setContentView(layout);
		choose.requestFocus();
	}

	private void showCopying() {
		LinearLayout layout = new LinearLayout(this);
		layout.setOrientation(LinearLayout.VERTICAL);
		layout.setGravity(Gravity.CENTER);
		layout.setBackgroundColor(Color.BLACK);
		layout.addView(new ProgressBar(this));
		TextView text = new TextView(this);
		text.setText("Copying game files...");
		text.setTextColor(Color.WHITE);
		text.setGravity(Gravity.CENTER);
		text.setPadding(0, dp(16), 0, 0);
		layout.addView(text);
		setContentView(layout);
	}

	private void openFolderPicker() {
		startActivityForResult(new Intent(Intent.ACTION_OPEN_DOCUMENT_TREE), REQUEST_OPEN_DATA_FOLDER);
	}

	@Override
	protected void onActivityResult(int requestCode, int resultCode, Intent data) {
		super.onActivityResult(requestCode, resultCode, data);
		if (requestCode == REQUEST_OPEN_DATA_FOLDER && resultCode == RESULT_OK
				&& data != null && data.getData() != null) {
			final Uri tree = data.getData();
			showCopying();
			new Thread(new Runnable() {
				@Override
				public void run() {
					final String error = copyDataFiles(tree);
					runOnUiThread(new Runnable() {
						@Override
						public void run() {
							if (error != null) {
								showDataPicker(error);
							} else {
								launchGame();
							}
						}
					});
				}
			}).start();
		}
	}

	/** Runs on a background thread. Returns null when done, or a message for the player. */
	private String copyDataFiles(Uri tree) {
		Uri[] found = new Uri[DATA_FILES.length];
		StringBuilder missing = new StringBuilder();
		for (int i = 0; i < DATA_FILES.length; i++) {
			found[i] = findFile(tree, DATA_FILES[i]);
			if (found[i] == null) {
				missing.append(missing.length() == 0 ? "" : ", ").append(DATA_FILES[i]);
			}
		}
		if (missing.length() > 0) {
			return "Couldn't find " + missing + " in that folder.";
		}
		try {
			for (int i = 0; i < DATA_FILES.length; i++) {
				File temp = new File(getFilesDir(), DATA_FILES[i] + ".tmp");
				copy(found[i], temp);
				if (!temp.renameTo(new File(getFilesDir(), DATA_FILES[i]))) {
					return "Couldn't finish copying the game files. Please try again.";
				}
			}
		} catch (IOException e) {
			for (String name : DATA_FILES) {
				//noinspection ResultOfMethodCallIgnored
				new File(getFilesDir(), name).delete();
			}
			return "Couldn't copy the game files: " + e.getMessage();
		}
		return null;
	}

	private Uri findFile(Uri tree, String name) {
		Uri children = DocumentsContract.buildChildDocumentsUriUsingTree(tree,
				DocumentsContract.getTreeDocumentId(tree));
		Cursor cursor = getContentResolver().query(children, new String[]{
				DocumentsContract.Document.COLUMN_DOCUMENT_ID,
				DocumentsContract.Document.COLUMN_DISPLAY_NAME}, null, null, null);
		if (cursor == null) {
			return null;
		}
		try {
			while (cursor.moveToNext()) {
				if (name.equalsIgnoreCase(cursor.getString(1))) {
					return DocumentsContract.buildDocumentUriUsingTree(tree, cursor.getString(0));
				}
			}
		} finally {
			cursor.close();
		}
		return null;
	}

	private void copy(Uri from, File to) throws IOException {
		InputStream in = getContentResolver().openInputStream(from);
		if (in == null) {
			throw new IOException("can't open " + from);
		}
		OutputStream out = new FileOutputStream(to);
		try {
			byte[] buffer = new byte[64 * 1024];
			int n;
			while ((n = in.read(buffer)) != -1) {
				out.write(buffer, 0, n);
			}
		} finally {
			in.close();
			out.close();
		}
	}

	// ---- lifecycle ----

	@Override
	protected void onPause() {
		super.onPause();
		LogFiles.markNotRunning(this);
		if (carnageView != null) {
			carnageView.setAppPaused(true);
		}
	}

	@Override
	protected void onResume() {
		super.onResume();
		setImmersive();
		LogFiles.markRunning(this);
		if (carnageView != null) {
			carnageView.setAppPaused(false);
		}
	}

	@Override
	public void onWindowFocusChanged(boolean hasFocus) {
		super.onWindowFocusChanged(hasFocus);
		if (hasFocus) {
			setImmersive();
		}
	}

	void setImmersive() {
		if (Build.VERSION.SDK_INT >= 19) {
			getWindow().getDecorView().setSystemUiVisibility(
					View.SYSTEM_UI_FLAG_LAYOUT_STABLE
							| View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION
							| View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN
							| View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
							| View.SYSTEM_UI_FLAG_FULLSCREEN
							| View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY);
		}
	}

	private int dp(float dp) {
		return (int) TypedValue.applyDimension(TypedValue.COMPLEX_UNIT_DIP, dp,
				getResources().getDisplayMetrics());
	}
}
