package wootbeer.opcarnage;

import android.app.ActivityManager;
import android.app.ApplicationExitInfo;
import android.content.ClipData;
import android.content.Context;
import android.content.Intent;
import android.content.pm.PackageInfo;
import android.net.Uri;
import android.os.Build;
import android.util.Log;

import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.OutputStream;
import java.io.PrintWriter;
import java.io.RandomAccessFile;
import java.io.StringWriter;
import java.nio.charset.Charset;
import java.text.SimpleDateFormat;
import java.util.Date;
import java.util.List;
import java.util.Locale;

/**
 * The game's logs, for players to send with a bug report (as in warecomp and snprecomp). In the
 * app's private storage: log.txt (everything the game logs, plat_android.cpp), crash_log.txt (a
 * native crash, plat_android.cpp), java_crash.txt, and the same from the run before. A marker
 * file exists while the game is in the foreground, so finding it at the next start means the
 * last run ended in a crash (or was killed while in use).
 */
final class LogFiles {
	private static final String TAG = "Carnage";

	private static final String LOG = "log.txt";
	private static final String CRASH_LOG = "crash_log.txt";
	private static final String JAVA_CRASH_LOG = "java_crash.txt";
	private static final String PREVIOUS_LOG = "log_previous.txt";
	private static final String PREVIOUS_CRASH_LOG = "crash_log_previous.txt";
	private static final String PREVIOUS_JAVA_CRASH_LOG = "java_crash_previous.txt";
	private static final String RUNNING_MARKER = "running";

	/** Only so much of each log goes in the shared file: its end, where the trouble is. */
	private static final int MAX_LOG_BYTES = 512 * 1024;

	private LogFiles() {
	}

	/**
	 * At the start of a run, before the game writes anything: the last run's logs become the
	 * previous run's. Returns whether the last run ended in a crash.
	 */
	static boolean startRun(Context context) {
		File dir = context.getFilesDir();
		boolean crashed = new File(dir, RUNNING_MARKER).exists() && lastExitWasCrash(context);
		rotate(new File(dir, LOG), new File(dir, PREVIOUS_LOG));
		rotate(new File(dir, CRASH_LOG), new File(dir, PREVIOUS_CRASH_LOG));
		rotate(new File(dir, JAVA_CRASH_LOG), new File(dir, PREVIOUS_JAVA_CRASH_LOG));
		//noinspection ResultOfMethodCallIgnored
		new File(dir, RUNNING_MARKER).delete();
		return crashed;
	}

	/**
	 * Whether Android says the last run ended in a crash (Android 11+). The marker alone also
	 * stays behind when the app is stopped while in use (Android Studio's Run, Force stop).
	 * Older Android: the marker decides.
	 */
	private static boolean lastExitWasCrash(Context context) {
		if (Build.VERSION.SDK_INT < 30) {
			return true;
		}
		try {
			ActivityManager am = (ActivityManager) context.getSystemService(Context.ACTIVITY_SERVICE);
			List<ApplicationExitInfo> exits = am.getHistoricalProcessExitReasons(context.getPackageName(), 0, 1);
			if (exits.isEmpty()) {
				return false;
			}
			ApplicationExitInfo last = exits.get(0);
			switch (last.getReason()) {
				case ApplicationExitInfo.REASON_CRASH:
				case ApplicationExitInfo.REASON_CRASH_NATIVE:
				case ApplicationExitInfo.REASON_ANR:
					return true;
				case ApplicationExitInfo.REASON_SIGNALED: {
					int signal = last.getStatus();   // SIGILL, SIGABRT, SIGBUS, SIGFPE, SIGSEGV
					return signal == 4 || signal == 6 || signal == 7 || signal == 8 || signal == 11;
				}
				default:
					return false;
			}
		} catch (Exception e) {
			return true;
		}
	}

	private static void rotate(File current, File previous) {
		//noinspection ResultOfMethodCallIgnored
		previous.delete();
		if (current.exists() && !current.renameTo(previous)) {
			//noinspection ResultOfMethodCallIgnored
			current.delete();
		}
	}

	/** Writes an uncaught Java exception to java_crash.txt, then lets Android handle it as before. */
	static void catchJavaCrashes(Context context) {
		final File file = new File(context.getFilesDir(), JAVA_CRASH_LOG);
		final Thread.UncaughtExceptionHandler previous = Thread.getDefaultUncaughtExceptionHandler();
		Thread.setDefaultUncaughtExceptionHandler(new Thread.UncaughtExceptionHandler() {
			@Override
			public void uncaughtException(Thread thread, Throwable error) {
				try {
					OutputStream out = new FileOutputStream(file);
					try {
						StringWriter trace = new StringWriter();
						error.printStackTrace(new PrintWriter(trace));
						write(out, "Uncaught exception on thread \"" + thread.getName() + "\" at "
								+ timestamp(System.currentTimeMillis()) + ":\n" + trace);
					} finally {
						out.close();
					}
				} catch (Throwable ignored) {
					// nothing more to do
				}
				if (previous != null) {
					previous.uncaughtException(thread, error);
				}
			}
		});
	}

	/** The game is in the foreground: a crash from here on leaves the marker behind. */
	static void markRunning(Context context) {
		try {
			//noinspection ResultOfMethodCallIgnored
			new File(context.getFilesDir(), RUNNING_MARKER).createNewFile();
		} catch (IOException e) {
			Log.w(TAG, "Couldn't create the running marker", e);
		}
	}

	/** In the background or quitting: being closed from there isn't a crash. */
	static void markNotRunning(Context context) {
		//noinspection ResultOfMethodCallIgnored
		new File(context.getFilesDir(), RUNNING_MARKER).delete();
	}

	/** A share sheet for one text file with the device, the app's version and both runs' logs, or null. */
	static Intent shareIntent(Context context) {
		File file;
		try {
			file = writeReport(context);
		} catch (IOException e) {
			Log.e(TAG, "Couldn't write the log for sharing", e);
			return null;
		}
		Uri uri = LogProvider.uriFor(context, file);
		Intent send = new Intent(Intent.ACTION_SEND);
		send.setType("text/plain");
		send.putExtra(Intent.EXTRA_STREAM, uri);
		send.putExtra(Intent.EXTRA_SUBJECT, "Operation Carnage log");
		send.setClipData(ClipData.newRawUri(file.getName(), uri));
		send.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
		Intent chooser = Intent.createChooser(send, "Share the game's log");
		chooser.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
		return chooser;
	}

	private static File writeReport(Context context) throws IOException {
		File folder = LogProvider.folder(context);
		if (!folder.isDirectory() && !folder.mkdirs()) {
			throw new IOException("Couldn't create " + folder);
		}
		File report = new File(folder, "OperationCarnage-log.txt");
		File dir = context.getFilesDir();
		OutputStream out = new FileOutputStream(report);
		try {
			write(out, header(context));
			write(out, exitReasons(context));
			section(out, "Crash, this run", new File(dir, CRASH_LOG));
			section(out, "Java crash, this run", new File(dir, JAVA_CRASH_LOG));
			section(out, "Log, this run", new File(dir, LOG));
			section(out, "Crash, run before", new File(dir, PREVIOUS_CRASH_LOG));
			section(out, "Java crash, run before", new File(dir, PREVIOUS_JAVA_CRASH_LOG));
			section(out, "Log, run before", new File(dir, PREVIOUS_LOG));
		} finally {
			out.close();
		}
		return report;
	}

	@SuppressWarnings("deprecation")
	private static String header(Context context) {
		String version = "unknown";
		try {
			PackageInfo info = context.getPackageManager().getPackageInfo(context.getPackageName(), 0);
			version = info.versionName + " (" + info.versionCode + ")";
		} catch (Exception e) {
			// leave it unknown
		}
		StringBuilder text = new StringBuilder();
		text.append("Operation Carnage ").append(version).append('\n');
		text.append("Device: ").append(Build.MANUFACTURER).append(' ').append(Build.MODEL)
				.append(" (").append(Build.DEVICE).append(", ").append(Build.HARDWARE).append(")\n");
		if (Build.VERSION.SDK_INT >= 31) {
			text.append("SoC: ").append(Build.SOC_MANUFACTURER).append(' ').append(Build.SOC_MODEL).append('\n');
		}
		text.append("Android ").append(Build.VERSION.RELEASE).append(" (API ").append(Build.VERSION.SDK_INT).append(")\n");
		text.append("Shared: ").append(timestamp(System.currentTimeMillis())).append('\n');
		return text.toString();
	}

	private static void section(OutputStream out, String title, File file) throws IOException {
		if (!file.exists()) {
			write(out, "\n===== " + title + ": none =====\n");
			return;
		}
		write(out, "\n===== " + title + " (written " + timestamp(file.lastModified()) + ") =====\n");
		RandomAccessFile in = new RandomAccessFile(file, "r");
		try {
			long length = in.length();
			if (length > MAX_LOG_BYTES) {
				write(out, "[... the first " + (length - MAX_LOG_BYTES) + " bytes left out ...]\n");
				in.seek(length - MAX_LOG_BYTES);
			}
			byte[] buf = new byte[64 * 1024];
			int n;
			while ((n = in.read(buf)) > 0) {
				out.write(buf, 0, n);
			}
		} finally {
			in.close();
		}
	}

	/** Why Android says the app's last runs ended (Android 11+): crashes, low memory, the user... */
	private static String exitReasons(Context context) {
		StringBuilder text = new StringBuilder("\n===== How the last runs ended (Android) =====\n");
		if (Build.VERSION.SDK_INT < 30) {
			return text.append("Not available before Android 11.\n").toString();
		}
		try {
			ActivityManager am = (ActivityManager) context.getSystemService(Context.ACTIVITY_SERVICE);
			List<ApplicationExitInfo> exits = am.getHistoricalProcessExitReasons(context.getPackageName(), 0, 4);
			if (exits.isEmpty()) {
				text.append("None recorded.\n");
			}
			for (ApplicationExitInfo exit : exits) {
				text.append(timestamp(exit.getTimestamp())).append(": ").append(exitReasonName(exit.getReason()))
						.append(", status ").append(exit.getStatus())
						.append(", memory ").append(exit.getPss() / 1024).append(" MB");
				if (exit.getDescription() != null) {
					text.append(": ").append(exit.getDescription());
				}
				text.append('\n');
			}
		} catch (Exception e) {
			text.append("Couldn't read them: ").append(e).append('\n');
		}
		return text.toString();
	}

	private static String exitReasonName(int reason) {
		switch (reason) {
			case ApplicationExitInfo.REASON_EXIT_SELF: return "exited by itself";
			case ApplicationExitInfo.REASON_SIGNALED: return "killed by a signal";
			case ApplicationExitInfo.REASON_LOW_MEMORY: return "killed for low memory";
			case ApplicationExitInfo.REASON_CRASH: return "Java crash";
			case ApplicationExitInfo.REASON_CRASH_NATIVE: return "native crash";
			case ApplicationExitInfo.REASON_ANR: return "not responding (ANR)";
			case ApplicationExitInfo.REASON_INITIALIZATION_FAILURE: return "failed to start";
			case ApplicationExitInfo.REASON_EXCESSIVE_RESOURCE_USAGE: return "excessive resource use";
			case ApplicationExitInfo.REASON_USER_REQUESTED: return "closed by the user";
			case ApplicationExitInfo.REASON_USER_STOPPED: return "stopped by the user";
			case ApplicationExitInfo.REASON_OTHER: return "other (system)";
			default: return "reason " + reason;
		}
	}

	private static String timestamp(long millis) {
		return new SimpleDateFormat("yyyy-MM-dd HH:mm:ss", Locale.ROOT).format(new Date(millis));
	}

	private static void write(OutputStream out, String text) throws IOException {
		out.write(text.getBytes(Charset.forName("UTF-8")));
	}
}
