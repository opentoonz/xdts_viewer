#include "mywindow.h"
#include "myparams.h"
#include "pathutils.h"
#include "instancemanager.h"

#include <iostream>

// Qt includes
#include <QApplication>
#include <QTranslator>
#include <QDir>
#include <QScreen>

#ifndef __MACOS__
#include <QStyleFactory>
#include <QStyleHints>
// private header for QWindowsApplication::setWinTabEnabled()
// QWindowsApplication::setWinTabEnabled() のためのprivateヘッダ
#include <QtGui/private/qguiapplication_p.h>
#include <windows.h>
#endif
//-----------------------------------------------------------------------------

#ifndef __MACOS__
namespace {
// Qt 5 used the Windows default GUI font (e.g. MS UI Gothic on Japanese
// systems) while Qt 6 uses another one. Set the same font as Qt 5 did.
// Qt 5はWindowsの既定GUIフォント（日本語環境ではMS UI Gothic）を使っていたが、
// Qt 6は別のフォントになる。Qt 5と同じフォントを設定する。
void setQt5DefaultFont(QApplication& a) {
  LOGFONTW lf;
  if (!GetObjectW(GetStockObject(DEFAULT_GUI_FONT), sizeof(lf), &lf)) return;
  QString family = QString::fromWCharArray(lf.lfFaceName);
  if (family == "MS Shell Dlg") family = "MS Shell Dlg 2";
  HDC dc  = GetDC(nullptr);
  int dpi = GetDeviceCaps(dc, LOGPIXELSY);
  ReleaseDC(nullptr, dc);

  // setFont() without a class name resets the fonts of these classes, so keep
  // and restore them.
  // クラス名なしのsetFont()はクラスごとのフォントも消すため、退避して戻す。
  const char* classes[] = {"QMenu", "QMenuBar", "QMessageBox", "QTipLabel",
                           "QAbstractItemView"};
  QList<QFont> classFonts;
  for (auto name : classes) classFonts.append(QApplication::font(name));
  a.setFont(QFont(family, qRound(qAbs(lf.lfHeight) * 72.0 / dpi)));
  for (int i = 0; i < classFonts.size(); i++)
    a.setFont(classFonts[i], classes[i]);
}
}  // namespace
#endif
//-----------------------------------------------------------------------------

int main(int argc, char* argv[]) {
  // Qt 6 always enables high DPI scaling. Round the scale factor to an integer
  // as Qt 5 did, to keep the same appearance.
  // Qt 6は常に高DPIスケーリングが有効。見た目を保つため、Qt 5と同様に
  // 拡大率を整数に丸める。
  QGuiApplication::setHighDpiScaleFactorRoundingPolicy(
      Qt::HighDpiScaleFactorRoundingPolicy::Round);
  QApplication a(argc, argv);
#ifndef __MACOS__
  // Keep the appearance of the Qt 5 version on Windows: Qt 6 would otherwise
  // use the Windows 11 style and follow the system dark mode.
  // WindowsではQt 5版の見た目を維持する。指定しないとQt 6はWindows 11の
  // スタイルになり、システムのダークモードにも追従する。
  a.styleHints()->setColorScheme(Qt::ColorScheme::Light);
  a.setStyle(QStyleFactory::create("windowsvista"));
  setQt5DefaultFont(a);
#endif
  a.setApplicationName("XDTS Viewer");
  a.setApplicationVersion("1.3.0");

  // Compress tablet events with application attributes instead of implementing
  // the delay-timer by ourselves
  a.setAttribute(Qt::AA_CompressHighFrequencyEvents);
  a.setAttribute(Qt::AA_CompressTabletEvents);

  MyParams::instance()->initialize();

  QTranslator tra;
  QString lang = MyParams::instance()->language();
  if (lang != "en") {
    QString qmFileName = QString("XDTS_Viewer_%1").arg(lang);
    if (QDir(PathUtils::getTranslationFolderPath())
            .exists(qmFileName + ".qm")) {
      if (tra.load(qmFileName, PathUtils::getTranslationFolderPath()))
        a.installTranslator(&tra);
    }
  }

  // Single-instance / multi-window coordination. Use QApplication::arguments()
  // (not raw argv) so non-ASCII paths survive on Windows. A Forwarded process
  // has already handed its request to the running mothership and must exit
  // without doing any of the setup below; a Mothership process never shows a
  // window and just serves IPC requests until every worker window has closed.
  // 単一起動・マルチウィンドウの調整。非ASCIIパスがWindowsで壊れないよう、
  // 生のargvではなくQApplication::arguments()を使う。Forwarded(転送済み)の
  // 場合は既に稼働中の母艦へ要求を渡し終えているため、以下の初期化を一切
  // 行わずに終了する。Mothership(母艦)の場合はウィンドウを表示せず、全ての
  // ワーカーウィンドウが閉じるまでIPC要求を処理し続ける。
  QString initialPath;
  InstanceManager::Role role =
      InstanceManager::instance()->bootstrap(a.arguments(), initialPath);
  if (role == InstanceManager::Role::Forwarded) return 0;

#ifdef __MACOS__
  // On macOS, Finder/`open` requests for a file other than the one this
  // process was launched with don't start a new process (Launch Services
  // treats the bundle as already running); they arrive as a
  // QFileOpenEvent on whichever process is already running instead. This
  // has no effect on Windows, where every launch is a fresh process with
  // its own argv.
  // macOSでは、起動時に渡されたのとは別のファイルに対するFinder/`open`の
  // 要求は新規プロセスを起動しない（Launch Servicesがバンドルを既に
  // 実行中とみなすため）。代わりに、既に実行中のいずれかのプロセスへ
  // QFileOpenEventとして届く。各起動が固有のargvを持つ新規プロセスと
  // なるWindowsでは影響しない。
  qApp->installEventFilter(InstanceManager::instance());
#endif

  if (role == InstanceManager::Role::Mothership) return a.exec();

  MyParams::instance()->initStamps();

#ifndef __MACOS__
  // Wacom recommends WinTab over Windows Ink.
  // WacomはWindows InkよりWinTabを推奨している。
  if (auto windowsApp =
          a.nativeInterface<QNativeInterface::Private::QWindowsApplication>())
    windowsApp->setWinTabEnabled(true);
#endif

  if (!initialPath.isEmpty())
    MyParams::instance()->setCurrentXdtsPath(initialPath);
  MyWindow w;

  // Worker windows receive reload/activate pushes from the mothership when
  // another launch requests the file already open in this window.
  // ワーカーウィンドウは、別の起動がこのウィンドウで既に開いているファイル
  // を要求した際、母艦からの再読み込み・前面化の指示を受け取る。
  if (role == InstanceManager::Role::Worker) {
    QObject::connect(InstanceManager::instance(),
                     &InstanceManager::reloadAndActivateRequested, &w,
                     &MyWindow::reloadAndActivate);
    QObject::connect(InstanceManager::instance(),
                     &InstanceManager::cspLinkStatusChanged, &w,
                     &MyWindow::onCspLinkStatusChanged);
  }

  QRect geometry = MyParams::instance()->loadWindowGeometry();
  if (!geometry.isNull()) {
    for (auto screen : a.screens()) {
      if (screen->availableGeometry().contains(geometry.center())) {
        w.setGeometry(geometry);
        break;
      }
    }
  }

  w.show();
  w.initialize();
  int ret = a.exec();
  return ret;
}