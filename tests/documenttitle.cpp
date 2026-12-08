#include <QApplication>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QMainWindow>
#include <QMdiArea>
#include <QMdiSubWindow>
#include <QMessageBox>
#include <QPushButton>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>
#include <QWindow>

#include <document.h>
#include <documentmanager.h>
#include <gcodeworkshop.h>

class DocumentTitleTest : public QObject
{
	Q_OBJECT

private slots:
	void activePathAndWindowModes();
};

static bool saveAs(GCodeWorkShop* app, const QString& fileName, QString* warning)
{
	QTimer timer;
	bool selected = false;
	QObject::connect(&timer, &QTimer::timeout, [&]() {
		QWidget* modal = QApplication::activeModalWidget();
		if (auto* dialog = qobject_cast<QFileDialog*>(modal)) {
			if (!selected) {
				selected = true;
				dialog->selectFile(fileName);
				QMetaObject::invokeMethod(dialog, "accept");
			}
		} else if (auto* message = qobject_cast<QMessageBox*>(modal)) {
			if (auto* save = message->button(QMessageBox::Save)) {
				save->click();
			} else {
				if (warning) {
					*warning = message->text();
				}
				message->accept();
			}
		}
	});
	timer.start(10);
	QTimer timeout;
	timeout.setSingleShot(true);
	QObject::connect(&timeout, &QTimer::timeout, []() {
		if (auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget())) {
			dialog->reject();
		}
	});
	timeout.start(5000);
	bool result = app->saveAs();
	return result && selected && timeout.isActive();
}

void DocumentTitleTest::activePathAndWindowModes()
{
	QApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
	QTemporaryDir temp;
	QVERIFY(temp.isValid());
	QDir root(temp.path());
	QVERIFY(root.mkdir("first"));
	QVERIFY(root.mkdir("second"));
	const QString first = root.filePath("first/program.nc");
	const QString second = root.filePath("second/program.nc");
	for (const QString& name : {first, second}) {
		QFile file(name);
		QVERIFY(file.open(QIODevice::WriteOnly));
		QVERIFY(file.write("O1234\nG00 X1\n") > 0);
	}

	GCodeWorkShop* app = GCodeWorkShop::instance();
	QMainWindow* window = app->mainWindow();
	QMdiArea* area = window->findChild<QMdiArea*>();
	QVERIFY(area);
	window->show();
	app->openFile(first);
	QCoreApplication::processEvents();
	Document* doc1 = app->activeDocument();
	QVERIFY(doc1);
	const QString path1 = QDir::toNativeSeparators(QFileInfo(first).canonicalFilePath());
	const QString path2 = QDir::toNativeSeparators(QFileInfo(second).canonicalFilePath());
	QCOMPARE(window->windowHandle()->title(), QString("GCodeWorkShop - [%1]").arg(path1));

	app->openFile(second);
	QCoreApplication::processEvents();
	Document* doc2 = app->activeDocument();
	QVERIFY(doc2);
	QVERIFY(doc1 != doc2);
	QCOMPARE(window->windowHandle()->title(), QString("GCodeWorkShop - [%1]").arg(path2));

	QVERIFY(app->documentManager()->setActiveDocument(doc1));
	QCoreApplication::processEvents();
	QCOMPARE(window->windowHandle()->title(), QString("GCodeWorkShop - [%1]").arg(path1));

	doc1->setModified(true);
	QCOMPARE(window->windowHandle()->title(), QString("GCodeWorkShop - [%1]*").arg(path1));
	doc1->setModified(false);
	QCOMPARE(window->windowHandle()->title(), QString("GCodeWorkShop - [%1]").arg(path1));

	auto* subwindow = qobject_cast<QMdiSubWindow*>(doc1->widget()->parentWidget());
	QVERIFY(subwindow);
	subwindow->showNormal();
	QCoreApplication::processEvents();
	QCOMPARE(window->windowHandle()->title(), QString("GCodeWorkShop - [%1]").arg(path1));
	area->setViewMode(QMdiArea::TabbedView);
	QCoreApplication::processEvents();
	QCOMPARE(window->windowHandle()->title(), QString("GCodeWorkShop - [%1]").arg(path1));
	QVERIFY(app->documentManager()->setActiveDocument(doc2));
	QCoreApplication::processEvents();
	QCOMPARE(window->windowHandle()->title(), QString("GCodeWorkShop - [%1]").arg(path2));
	QVERIFY(app->documentManager()->setActiveDocument(doc1));
	area->setViewMode(QMdiArea::SubWindowView);
	subwindow->showMaximized();
	QCoreApplication::processEvents();
	QCOMPARE(window->windowHandle()->title(), QString("GCodeWorkShop - [%1]").arg(path1));

	const QString childTitle = doc1->widget()->windowTitle();
	doc1->widget()->setWindowTitle("Custom document title[*]");
	QCOMPARE(subwindow->windowTitle(), QString("Custom document title[*]"));
	QCOMPARE(window->windowHandle()->title(), QString("GCodeWorkShop - [%1]").arg(path1));
	doc1->widget()->setWindowTitle(childTitle);
	QVERIFY(app->documentManager()->setActiveDocument(doc2));
	QCoreApplication::processEvents();
	QCOMPARE(window->windowHandle()->title(), QString("GCodeWorkShop - [%1]").arg(path2));
	QVERIFY(app->documentManager()->setActiveDocument(doc1));
	QCoreApplication::processEvents();
	QCOMPARE(window->windowHandle()->title(), QString("GCodeWorkShop - [%1]").arg(path1));

	const QString saved = root.filePath("first/renamed.nc");
	QVERIFY(saveAs(app, saved, nullptr));
	QCOMPARE(doc1->filePath(), saved);
	const QString savedNative = QDir::toNativeSeparators(saved);
	QCOMPARE(window->windowHandle()->title(), QString("GCodeWorkShop - [%1]").arg(savedNative));

	QFile readonly(root.filePath("first/readonly.nc"));
	QVERIFY(readonly.open(QIODevice::WriteOnly));
	readonly.close();
	QVERIFY(readonly.setPermissions(QFile::ReadOwner | QFile::ReadUser | QFile::ReadGroup | QFile::ReadOther));
	doc1->setModified(true);
	QString warning;
	QVERIFY(!saveAs(app, readonly.fileName(), &warning));
	QVERIFY(readonly.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ReadUser | QFile::WriteUser));
	QVERIFY2(warning.contains(readonly.fileName()), qPrintable(warning));
	QCOMPARE(doc1->filePath(), saved);
	QCOMPARE(window->windowHandle()->title(), QString("GCodeWorkShop - [%1]*").arg(savedNative));
	doc1->setModified(false);

	Document* untitled = app->newFile();
	QVERIFY(untitled);
	QCoreApplication::processEvents();
	QCOMPARE(window->windowHandle()->title(), QString("GCodeWorkShop - [%1 (unsaved)]").arg(untitled->fileName()));
	QVERIFY(!window->windowHandle()->title().contains(path1));
	const QString untitledName = untitled->fileName();
	QVERIFY(readonly.setPermissions(QFile::ReadOwner | QFile::ReadUser | QFile::ReadGroup | QFile::ReadOther));
	warning.clear();
	QVERIFY(!saveAs(app, readonly.fileName(), &warning));
	QVERIFY(readonly.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ReadUser | QFile::WriteUser));
	QVERIFY(warning.contains(readonly.fileName()));
	QVERIFY(untitled->isUntitled());
	QCOMPARE(untitled->fileName(), untitledName);
	QCOMPARE(window->windowHandle()->title(), QString("GCodeWorkShop - [%1 (unsaved)]").arg(untitledName));
	const QString newlySaved = root.filePath("first/new.nc");
	QVERIFY(saveAs(app, newlySaved, nullptr));
	QVERIFY(!untitled->isUntitled());
	QCOMPARE(window->windowHandle()->title(), QString("GCodeWorkShop - [%1]").arg(QDir::toNativeSeparators(newlySaved)));
	QVERIFY(untitled->close());
	QCoreApplication::processEvents();
	QVERIFY(doc1->close());
	QCoreApplication::processEvents();
	QCOMPARE(window->windowHandle()->title(), QString("GCodeWorkShop - [%1]").arg(path2));
	QVERIFY(doc2->close());
	QCoreApplication::processEvents();
	QCOMPARE(window->windowHandle()->title(), QString("GCodeWorkShop"));
}

QTEST_MAIN(DocumentTitleTest)
#include "documenttitle.moc"
