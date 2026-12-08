#include <QColor>
#include <QColorDialog>
#include <QCheckBox>
#include <QFont>
#include <QFontDialog>
#include <QLabel>
#include <QPushButton>
#include <QSettings>
#include <QTemporaryDir>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextLayout>
#include <QTimer>
#include <QtTest>

#include "highlighter.h"
#include "highlightmode.h"
#include "gui/setup/setupdialog.h"

class ModalHighlightTest : public QObject
{
	Q_OBJECT

private:
	static HighlightColors colors()
	{
		HighlightColors colors{};
		colors.modalMotionColors = true;
		colors.rapidColor = 0xcc0000;
		colors.linearColor = 0x008800;
		colors.clockwiseArcColor = 0x0000cc;
		colors.counterclockwiseArcColor = 0x8800cc;
		colors.commentColor = 0x777777;
		colors.gColor = 0x123456;
		colors.mColor = 0x654321;
		return colors;
	}

	static QColor colorAt(const QTextDocument& document, int line, int index = 0)
	{
		const QTextBlock block = document.findBlockByNumber(line);
		for (const auto& range : block.layout()->formats()) {
			if (index >= range.start && index < range.start + range.length) {
				return range.format.foreground().color();
			}
		}
		return QColor();
	}

	static int weightAt(const QTextDocument& document, int line, int index)
	{
		const QTextBlock block = document.findBlockByNumber(line);
		for (const auto& range : block.layout()->formats()) {
			if (index >= range.start && index < range.start + range.length &&
			        range.format.hasProperty(QTextFormat::FontWeight)) {
				return range.format.fontWeight();
			}
		}
		return document.defaultFont().weight();
	}

private slots:
	void modalLinesAndComments()
	{
		QTextDocument document;
		document.documentLayout();
		Highlighter highlighter(&document);
		highlighter.setHighlightMode(MODE_FANUC);
		highlighter.setHColors(colors(), QFont());
		document.setPlainText("G00 X1 (G01 X9)\nZ2 ; G03 X9\nM08\nG01X3\nX[#1+2]\nG02 X2 I1\nI2\nG03 Y2\n");
		highlighter.rehighlight();

		QCOMPARE(colorAt(document, 0), QColor(0xcc0000));
		QCOMPARE(colorAt(document, 0, 7), QColor(0x777777));
		QCOMPARE(colorAt(document, 1), QColor(0xcc0000));
		QCOMPARE(colorAt(document, 1, 5), QColor(0x777777));
		QCOMPARE(colorAt(document, 2), QColor(0x654321));
		QCOMPARE(colorAt(document, 3), QColor(0x008800));
		QCOMPARE(colorAt(document, 4), QColor(0x008800));
		QCOMPARE(colorAt(document, 5), QColor(0x0000cc));
		QCOMPARE(colorAt(document, 6), QColor(0x0000cc));
		QCOMPARE(colorAt(document, 7), QColor(0x8800cc));
	}

	void otherMotionAndIncrementalChanges()
	{
		QTextDocument document;
		document.documentLayout();
		Highlighter highlighter(&document);
		highlighter.setHighlightMode(MODE_FANUC);
		highlighter.setHColors(colors(), QFont());
		document.setPlainText("G00 X1\nX2\nG81 X3\nX4\nG01 X5\nG28 X0\nX6\nG80\nX7");
		highlighter.rehighlight();

		QCOMPARE(colorAt(document, 1), QColor(0xcc0000));
		QVERIFY(colorAt(document, 2) != QColor(0xcc0000));
		QVERIFY(colorAt(document, 3) != QColor(0xcc0000));
		QCOMPARE(colorAt(document, 4), QColor(0x008800));
		QVERIFY(colorAt(document, 5) != QColor(0x008800));
		QCOMPARE(colorAt(document, 6), QColor(0x008800));
		QVERIFY(colorAt(document, 8) != QColor(0x008800));

		QTextCursor cursor(document.findBlockByNumber(0));
		cursor.movePosition(QTextCursor::StartOfBlock);
		cursor.movePosition(QTextCursor::NextCharacter, QTextCursor::KeepAnchor, 3);
		cursor.insertText("G01");
		QTRY_COMPARE(colorAt(document, 1), QColor(0x008800));
	}

	void disabledAndLinuxCnc()
	{
		QTextDocument document;
		Highlighter highlighter(&document);
		HighlightColors settings = colors();
		settings.modalMotionColors = false;
		highlighter.setHighlightMode(MODE_FANUC);
		highlighter.setHColors(settings, QFont());
		document.setPlainText("G00 X1\nX2");
		highlighter.rehighlight();
		QCOMPARE(colorAt(document, 0), QColor(0x123456));
		QVERIFY(colorAt(document, 1) != QColor(0xcc0000));

		settings.modalMotionColors = true;
		highlighter.setHighlightMode(MODE_LINUXCNC);
		highlighter.setHColors(settings, QFont());
		highlighter.rehighlight();
		QCOMPARE(colorAt(document, 0), QColor(0xcc0000));
		QCOMPARE(colorAt(document, 1), QColor(0xcc0000));
	}

	void commentedAndUnsupportedCommands()
	{
		QTextDocument document;
		Highlighter highlighter(&document);
		highlighter.setHighlightMode(MODE_FANUC);
		highlighter.setHColors(colors(), QFont());
		document.setPlainText("G00 X1 (G01 (nested\nG02 X9) G01 X5) X3\nG04 X2\nX4\nG02.1 X5\nX6\nG03 Y2 ; G00 X9\nX7");
		highlighter.rehighlight();

		QCOMPARE(colorAt(document, 1), QColor(0x777777));
		QCOMPARE(colorAt(document, 1, 8), QColor(0x777777));
		QCOMPARE(colorAt(document, 1, 16), QColor(0xcc0000));
		QVERIFY(colorAt(document, 2) != QColor(0xcc0000));
		QCOMPARE(colorAt(document, 3), QColor(0xcc0000));
		QVERIFY(colorAt(document, 4) != QColor(0xcc0000));
		QVERIFY(colorAt(document, 5) != QColor(0xcc0000));
		QCOMPARE(colorAt(document, 6), QColor(0x8800cc));
		QCOMPARE(colorAt(document, 7), QColor(0x8800cc));
	}

	void settingsRoundTrip()
	{
		QTemporaryDir directory;
		QVERIFY(directory.isValid());
		QSettings settings(directory.filePath("colors.ini"), QSettings::IniFormat);
		GCoderStyle style;
		style.font = QFont("Courier New", 15);
		style.font.setBold(true);
		style.font.setItalic(true);
		style.font.setUnderline(true);
		style.font.setStrikeOut(true);
		style.hColors.macroBold = false;
		style.hColors.macroColor = 0x987654;
		style.hColors.modalMotionColors = false;
		style.hColors.rapidColor = 0x123456;
		style.hColors.linearColor = 0x234567;
		style.hColors.clockwiseArcColor = 0x345678;
		style.hColors.counterclockwiseArcColor = 0x456789;
		style.save(&settings);
		settings.sync();
		QCOMPARE(settings.status(), QSettings::NoError);

		QSettings reloadedSettings(directory.filePath("colors.ini"), QSettings::IniFormat);
		GCoderStyle restored;
		restored.load(&reloadedSettings);
		QCOMPARE(restored.font.family(), style.font.family());
		QCOMPARE(restored.font.pointSize(), style.font.pointSize());
		QVERIFY(restored.font.bold());
		QVERIFY(restored.font.italic());
		QVERIFY(restored.font.underline());
		QVERIFY(restored.font.strikeOut());
		QVERIFY(!restored.hColors.macroBold);
		QCOMPARE(restored.hColors.macroColor, 0x987654);
		QVERIFY(!restored.hColors.modalMotionColors);
		QCOMPARE(restored.hColors.rapidColor, 0x123456);
		QCOMPARE(restored.hColors.linearColor, 0x234567);
		QCOMPARE(restored.hColors.clockwiseArcColor, 0x345678);
		QCOMPARE(restored.hColors.counterclockwiseArcColor, 0x456789);
	}

	void legacyFontSettings()
	{
		QTemporaryDir directory;
		QVERIFY(directory.isValid());
		QSettings settings(directory.filePath("legacy.ini"), QSettings::IniFormat);
		settings.setValue("GCoderStyle/FontName", "Courier New");
		settings.setValue("GCoderStyle/FontSize", 14);
		GCoderStyle restored;
		restored.load(&settings);
		QCOMPARE(restored.font.family(), QString("Courier New"));
		QCOMPARE(restored.font.pointSize(), 14);
		QVERIFY(!restored.font.bold());
		QVERIFY(restored.hColors.macroBold);
	}

	void fontAndMacroFormatting()
	{
		QTextDocument document;
		Highlighter highlighter(&document);
		HighlightColors settings = colors();
		settings.macroColor = 0x990099;
		settings.macroBold = true;
		QFont font("Courier New", 12);
		document.setDefaultFont(font);
		highlighter.setHighlightMode(MODE_FANUC);
		highlighter.setHColors(settings, font);
		document.setPlainText("IF[#1 EQ 1] GOTO123\nG01 X[SIN[30]] (IF GOTO)\n; GOTO");
		highlighter.rehighlight();

		QCOMPARE(colorAt(document, 0, 0), QColor(0x990099));
		QCOMPARE(colorAt(document, 0, 12), QColor(0x990099));
		QCOMPARE(weightAt(document, 0, 0), int(QFont::Bold));
		QCOMPARE(colorAt(document, 1, 0), QColor(0x008800));
		QCOMPARE(colorAt(document, 1, 7), QColor(0x990099));
		QCOMPARE(colorAt(document, 1, 16), QColor(0x777777));
		QCOMPARE(colorAt(document, 2, 2), QColor(0x777777));

		settings.macroBold = false;
		font.setBold(true);
		document.setDefaultFont(font);
		highlighter.setHColors(settings, font);
		highlighter.rehighlight();
		QCOMPARE(weightAt(document, 0, 0), int(QFont::Bold));
		QCOMPARE(weightAt(document, 0, 3), int(QFont::Bold));
		QCOMPARE(weightAt(document, 1, 0), int(QFont::Bold));
		QCOMPARE(weightAt(document, 1, 16), int(QFont::Bold));

		font.setBold(false);
		document.setDefaultFont(font);
		highlighter.setHColors(settings, font);
		highlighter.rehighlight();
		QCOMPARE(weightAt(document, 0, 0), int(QFont::Normal));
		QCOMPARE(weightAt(document, 1, 7), int(QFont::Normal));
		QCOMPARE(colorAt(document, 0, 0), QColor(0x990099));
	}

	void fontDialogAndMacroControls()
	{
		AppConfig config{};
		config.codeStyle.font = QFont("Courier New", 12);
		GUI::SetupDialog dialog(nullptr, &config);
		QFont selected("Courier New", 12);
		selected.setBold(true);
		selected.setItalic(true);
		bool foundFontDialog = false;
		QTimer::singleShot(0, &dialog, [&]() {
			auto* picker = qobject_cast<QFontDialog*>(QApplication::activeModalWidget());
			if (picker) {
				foundFontDialog = true;
				picker->setCurrentFont(selected);
				picker->accept();
			}
		});
		QTimer::singleShot(3000, &dialog, []() {
			auto* modal = qobject_cast<QDialog*>(QApplication::activeModalWidget());
			if (modal) modal->reject();
		});
		QVERIFY(QMetaObject::invokeMethod(&dialog, "changeFont"));
		QVERIFY(foundFontDialog);
		QVERIFY(dialog.getSettings().codeStyle.font.bold());
		QVERIFY(dialog.getSettings().codeStyle.font.italic());

		auto* macroBold = dialog.findChild<QCheckBox*>("macroBoldCheckBox");
		QVERIFY(macroBold);
		macroBold->setChecked(false);
		auto* macroColor = dialog.findChild<QPushButton*>("macroColorButton");
		QVERIFY(macroColor);
		bool foundColorDialog = false;
		QTimer::singleShot(0, &dialog, [&]() {
			auto* picker = qobject_cast<QColorDialog*>(QApplication::activeModalWidget());
			if (picker) {
				foundColorDialog = true;
				picker->setCurrentColor(QColor(0x129876));
				picker->accept();
			}
		});
		macroColor->click();
		QVERIFY(foundColorDialog);
		AppConfig changed = dialog.getSettings();
		QVERIFY(!changed.codeStyle.hColors.macroBold);
		QCOMPARE(changed.codeStyle.hColors.macroColor, 0x129876);
		GUI::SetupDialog reopened(nullptr, &changed);
		auto* label = reopened.findChild<QLabel*>("fontLabel");
		QVERIFY(label);
		QVERIFY(label->font().bold());
		QVERIFY(label->font().italic());
		QVERIFY(!reopened.findChild<QCheckBox*>("macroBoldCheckBox")->isChecked());
	}
};

QTEST_MAIN(ModalHighlightTest)
#include "modalhighlight.moc"
