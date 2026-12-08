/***************************************************************************
 *   Copyright (C) 2006-2018 by Artur Kozioł                               *
 *   artkoz78@gmail.com                                                    *
 *                                                                         *
 *   This file is part of GCodeWorkShop.                                   *
 *                                                                         *
 *   GCodeWorkShop is free software; you can redistribute it and/or modify *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 *   This program is distributed in the hope that it will be useful,       *
 *   but WITHOUT ANY WARRANTY; without even the implied warranty of        *
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the         *
 *   GNU General Public License for more details.                          *
 *                                                                         *
 *   You should have received a copy of the GNU General Public License     *
 *   along with this program; if not, write to the                         *
 *   Free Software Foundation, Inc.,                                       *
 *   59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.             *
 ***************************************************************************/

#include <QChar>                    // for QChar, operator==, operator<=, operator>=
#include <QColor>                   // for QColor
#include <QFont>                    // for QFont
#include <QRegularExpression>       // for QRegularExpression
#include <QRegularExpressionMatch>  // for QRegularExpressionMatch
#include <QString>                  // for QString, operator+
#include <QTextCharFormat>          // for QTextCharFormat
#include <QtGlobal>                 // for qMakeForeachContainer, foreach

#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
	#include <QStringList>
#else
	#include <QList>
	using QStringList = QList<QString>;
#endif

#include <gcoderstyle.h>            // for HighlightColors

#include "highlighter.h"
#include "highlightmode.h"  // for HighlightMode


Highlighter::Highlighter(QTextDocument* parent) : QSyntaxHighlighter(parent), highlightColors{}
{
	m_highlightMode = MODE_AUTO;
}

void Highlighter::setHColors(const HighlightColors hColors, const QFont fnt)
{
	font = fnt;
	highlightColors = hColors;

	loadRules();
}

void Highlighter::setHighlightMode(int mode)
{
	m_highlightMode = mode;
}

void Highlighter::loadRules()
{
	QStringList keywords;
	QStringList keywordPatterns;
	HighlightingRule rule;
	ProgNameHighlightingRule pogRule;
	QString pattern;

	keywordPatterns.clear();
	highlightRules.clear();
	macroHighlightRules.clear();
	commentHighlightRules.clear();
	progNameHighlightRules.clear();

	progNameFormat.setForeground(QColor(highlightColors.progNameColor));
	progNameFormat.setFontWeight(QFont::Bold);
	pogRule.format = progNameFormat;

	commentFormat.setForeground(QColor(highlightColors.commentColor));
	commentFormat.setFontWeight(font.weight());

	if (m_highlightMode == MODE_SINUMERIK_840
	        || m_highlightMode == MODE_OKUMA) { // variables names
		keywordFormat.setForeground(QColor(highlightColors.keyWordColor));
		keywordFormat.setFontWeight(font.weight());
		rule.pattern = QRegularExpression("\\b[A-Z_]{1,1}[A-Z0-9_]{1,}[A-Z_]{0,1}[A-Z0-9_]{0,}\\b");
		rule.format = keywordFormat;
		highlightRules.append(rule);
	}

	if (m_highlightMode == MODE_LINUXCNC) { // variables names
		keywordFormat.setForeground(QColor(highlightColors.keyWordColor));
		keywordFormat.setFontWeight(font.weight());
		rule.pattern =
		    QRegularExpression("[#]{1,1}[<]{1,1}\\b[A-Z_]{1,1}[A-Z0-9_]{1,}[A-Z_]{0,1}[A-Z0-9_-]{0,}\\b[>]{1,1}");
		rule.format = keywordFormat;
		highlightRules.append(rule);
	}

	//   if(m_highlightMode == MODE_SINUMERIK_840 || m_highlightMode == MODE_HEIDENHAIN)  // ; comment
	//   {
	//      QString pattern = ";(?!\\$).*$";
	//      rule.pattern = QRegularExpression(pattern);
	//
	//      keywordFormat.setForeground(QColor(highlightColors.commentColor));
	//      keywordFormat.setFontWeight(font.weight());
	//      rule.format = keywordFormat;
	//      commentHighlightRules.append(rule);
	//   }

	if (m_highlightMode == MODE_OKUMA || m_highlightMode == MODE_PHILIPS
	        || m_highlightMode == MODE_FANUC
	        || m_highlightMode == MODE_SINUMERIK
	        || m_highlightMode == MODE_AUTO) { // () comment
		commentStartExpression = QRegularExpression("[ \\t]\\(|^\\(");
		commentEndExpression = QRegularExpression("\\)");
	} else {
		commentStartExpression = QRegularExpression(";");
		commentEndExpression = QRegularExpression("$");
	}

	if (m_highlightMode == MODE_FANUC
	        || m_highlightMode == MODE_AUTO) { //FANUC
		keywords << "(OR|XOR|AND|NOT|EOR|EQ|NE|GT|LT|GE|LE|IF|THEN|ELSE)"
		         << "(SIN|COS|ATAN|TAN|TRUNC|ROUND|ABS|FIX|SQRT|SQR|BCD|BIN|ROUND|FUP|MOD|DROUND|DFIX|DFUP|DIV)"
		         << "(GOTO|END|DO)[0-9]{1,5}"
		         << "(DPRINT|WHILE|GOTO)";
		keywordPatterns.append(keywords);

		pattern = "\\b^O[0-9]{1,}\\b"; // FANUC
		pogRule.pattern = QRegularExpression(pattern);
		progNameHighlightRules.append(pogRule);

		pattern = "^(:)[0-9]{1,}";  // FANUC
		pogRule.pattern = QRegularExpression(pattern);
		progNameHighlightRules.append(pogRule);

		pattern = "^(<)[\\w\\S]{1,}(>)";  // FANUC
		pogRule.pattern = QRegularExpression(pattern);
		progNameHighlightRules.append(pogRule);
	}

	if (m_highlightMode == MODE_LINUXCNC) { //LinuxCNC
		keywords << "\\b(OR|XOR|AND|NOT|EQ|NE|GT|LT|GE|LE)\\b"
		         << "\\b(SIN|ASIN|COS|ACOS|TAN|ATAN|LN|FIX|ROUND|FUP|EXISTS|EXP|ABS|SQRT)\\b"
		         << "\\b(IF|ELSE|ENDIF|WHILE|ENDWHILE|DO|CONTINUE|RETURN)\\b"
		         << "\\b(SUB|ENDSUB|CALL)\\b";
		keywordPatterns.append(keywords);
	}

	if (m_highlightMode == MODE_OKUMA) { //OKUMA
		keywords << "\\b(ABS|DGRDX|GRDY|NOT|RTMDI)\\b"
		         << "\\b(AND|DGRDY|GRER|OR|RTI)\\b"
		         << "\\b(AG|DIN|GROF|PCIR|RTS)\\b"
		         << "\\b(ARC|DRAW|GRON|PMIL|SAVE)\\b"
		         << "\\b(ATAN|DROUND|GRSK|PMILR|SIN)\\b"
		         << "\\b(ATAN2|EIN|GRST|PRINT|SPRINT)\\b"
		         << "\\b(BCD|EMPTY|GT|RCIRI|SQRT)\\b"
		         << "\\b(BHC|EQ|HA|RCIRO|SQRX)\\b"
		         << "\\b(BIN|EOR|HB|RMILI|SQRY)\\b"
		         << "\\b(CALL|FA|HC|RMILO|TAN)\\b"
		         << "\\b(CLEAR|FB|IF|RH|TLCO)\\b"
		         << "\\b(COPY|FC|LAA|ROUND|TLFR)\\b"
		         << "\\b(COPYE|FIX|LE|RP|TLFOFF)\\b"
		         << "\\b(COS|FMILF|LPRINT|RQNFL|TLFON)\\b"
		         << "\\b(DA|FMILR|LT|RS|TLOK)\\b"
		         << "\\b(DB|FUP|MITCAN|RSQCO|TN)\\b"
		         << "\\b(DC|GE|MOD|RSQRI)\\b"
		         << "\\b(DEF|GOTO|MODIN|RSQRO)\\b"
		         << "\\b(DELETE|GRCI|MODOUT|RSTRT)\\b"
		         << "\\b(DFIX|GRCV|MSG|RT)\\b"
		         << "\\b(DFUP|GRDX|NE|RTMCR)\\b"
		         << "\\b(VC)[0-9]{1,3}\\b"
		         << "\\b(TG|OG|TLID)\\b"
		         << "\\b(NOEX|NCYL)\\b"
		         << "\\b(CLEAR|DRAW|DEF WORK|DIREC|CYLNDR|PT|LF|LC)\\b"
		         << "\\b(PSELECT)\\b"
		         << "\\bV[A-Z]{1,4}|V[A-Z]{1,3}[0-9]{1,1}\\b";
		keywordPatterns.append(keywords);

		pattern = "^\\$[A-Z]{1,1}[A-Z0-9_-]{1,}\\.(MIN|SSB|SDF|TOP|LIB|SUB|MSB)[%]{0,1}";  // OKUMA OSP
		pogRule.pattern = QRegularExpression(pattern);
		progNameHighlightRules.append(pogRule);

		pattern = "\\b(^O| O)[A-Z0-9]{2,}\\b";  // OKUMA
		pogRule.pattern = QRegularExpression(pattern);
		progNameHighlightRules.append(pogRule);

		pattern = "[A-Z]{1,1}[A-Z0-9_-]{1,}\\.(MIN|SSB|SDF|TOP|LIB|SUB|MSB)($|[ \\t])";  // OKUMA
		pogRule.pattern = QRegularExpression(pattern);
		progNameHighlightRules.append(pogRule);
	}

	if (m_highlightMode == MODE_SINUMERIK_840) { //SINUMERIK 840D
		keywords << "\\b(OR|XOR|AND|NOT|EOR|IF|THEN|ELSE|ENDIF|END|BEGIN|DEFINE|AS)\\b"
		         << "\\b(SIN|COS|ATAN|TAN|TRUNC|ROUND|ABS|FIX|SQRT|SQR|BCD|BIN|ROUND|FUP|MOD|DROUND|DFIX|DFUP|DIV)\\b"
		         << "\\b(DO|WHILE|ENDWHILE|FOR|TO|NEXT|REPEAT|UNTIL|WHEN|ENDFOR|LOOP|ENDLOOP)\\b"
		         << "\\b(GOSUB|RETURN|RETURN|RET|GET|PUT|READ|WRITE|true|false)\\b"
		         << "\\b(PROC|SUPA|STOPRE|MSG|SAVE|DISPLOF|SBLOF|PGM|ANG|AR|CHR|RND|AC)\\b"
		         << "\\b(VAR|MCALL|CALL|AP|RP|PRINT)\\b"
		         << "\\b(DEF ){0,1}(REAL |INT |AXIS |BOOL |CHAR |STRING |FRAME|STRING\\[[0-9]{1,3}\\] )\\b"
		         << "\\bDIAMO(N|F)|GOTO(B|F)\\b"
		         << "\\b[A]{0,1}(MIRROR|SCALE|ROT|TRANS)\\b"
		         << "\\b[AC]{0,1}(ROTS)\\b"
		         << "\\$\\b[MSTPAV]{1,1}[NCADM]{0,1}(_)[A-Z0-9_]{1,}\\b";
		keywordPatterns.append(keywords);

		pattern = "^(%_N_)[a-zA-Z0-9]{1,1}[a-zA-Z0-9_]{0,30}_(MPF|SPF|TEA|COM|INI|PLC|DEF)$"; // SINUMERIK >=810D
		pogRule.pattern = QRegularExpression(pattern);
		progNameHighlightRules.append(pogRule);

		pattern = "^;\\$PATH=/[A-Z0-9_//]{1,}$";  // SINUMERIK >=810D path
		pogRule.pattern = QRegularExpression(pattern);
		progNameHighlightRules.append(pogRule);
	}

	if (m_highlightMode == MODE_SINUMERIK) { //SINUMERIK OLD 810-880
		keywords << "@[0-9]{3,3}";
		keywordPatterns.append(keywords);

		pattern = "%\\b(MPF|SPF|TEA)[ \\t]{0,3}[0-9]{1,4}$\\b";
		pogRule.pattern = QRegularExpression(pattern);
		progNameHighlightRules.append(pogRule);
	}

	if (m_highlightMode == MODE_PHILIPS) { // PHILIPS
		keywords << "\\b(@714)\\b";
		keywordPatterns.append(keywords);

		pattern = "^%PM$";
		pogRule.pattern = QRegularExpression(pattern);
		progNameHighlightRules.append(pogRule);
	}

	if (m_highlightMode == MODE_HEIDENHAIN_ISO) { //HEIDENHAIN ISO
		keywords << "\\b(@714)\\b";
		keywordPatterns.append(keywords);

		pattern = "%F[0-9]{1,4}";
		pogRule.pattern = QRegularExpression(pattern);
		progNameHighlightRules.append(pogRule);
	}

	if (m_highlightMode == MODE_HEIDENHAIN) { //HEIDENHAIN DIALOG
		keywords << "\\b(CALL PGM |CALL LBL |TOOL CALL |BLK FORM |LBL )\\b"
		         << "\\b(CYCL DEF|SET UP|DEPTH|PECKG|RADIUS|DWELL|PECKING|CIRCULAR|POCKET|POS.-CYCLE CIRCLE)\\b"
		         << "\\b(CONTOUR|GEOM|MILLG|LABEL|SLOT|ROUGH-OUT|ALLOW|ANGLE|ROTATION|IROT|REP|TRAIN|IMAGE)\\b"
		         << "\\b(CYLINDER SURFACE|DATUM|SHIFT)\\b"
		         << "\\b(TOOL DEF|CC|FN|CT|LP|PR|IPA|PA|RR|RL|DR|DL|CR|LEN|DEP|LN|APPR|CP|FL)\\b"
		         << "\\b(FC|FSELECT|FPOL|CTP|CHF|LCT|DEP|FCT|AN|ERROR)\\b"
		         << "\\b(EQU|NE|GT|LT|GE|LE|GOTO|IF)\\b"
		         //<< "\\b(DR|DL)[+- ]{1,1}\\b"
		         << "\\b(MAX)\\b";
		keywordPatterns.append(keywords);

		pattern = "(BEGIN|END)([ \\t]PGM[ \\t])[a-zA-Z0-9_-+*]{1,}([ \\t]MM|[ \\t]INCH)";  // HEIDENHAIN
		pogRule.pattern = QRegularExpression(pattern);
		progNameHighlightRules.append(pogRule);
	}


	if (m_highlightMode == MODE_TOOLTIPS) { // EdytorNC Tooltips
		pattern = "^(\\[)(OKUMA|SINUMERIK|SINUMERIK_840|FANUC|PHILIPS|HEIDENHAIN|HEIDENHAIN_ISO|MODE_LINUXCNC)(\\])$"; //
		pogRule.pattern = QRegularExpression(pattern);
		progNameHighlightRules.append(pogRule);
	}

	keywordFormat.setForeground(QColor(highlightColors.macroColor));
	keywordFormat.setFontWeight(highlightColors.macroBold ? qMax(int(font.weight()), int(QFont::Bold)) : int(font.weight()));

	foreach (const QString& pattern, keywordPatterns) {
		rule.pattern = QRegularExpression(pattern);
		rule.format = keywordFormat;
		highlightRules.append(rule);
		macroHighlightRules.append(rule);
	}
}

void Highlighter::highlightBlock(const QString& tx)
{
	switch (m_highlightMode) {
	case MODE_OKUMA:
		highlightBlockOkumaRule(tx);
		break;

	case MODE_FANUC:
		highlightBlockFanucRule(tx);
		break;

	case MODE_SINUMERIK_840:
		highlightBlockSinuRule(tx);
		break;

	case MODE_PHILIPS:
	case MODE_SINUMERIK:
		highlightBlockSinuOldRule(tx);
		break;

	case MODE_HEIDENHAIN:
		highlightBlockHeidRule(tx);
		break;

	case MODE_HEIDENHAIN_ISO:
		highlightBlockHeidIsoRule(tx);
		break;

	case MODE_LINUXCNC:
		highlightBlockLinuxCNCRule(tx.toUpper());
		break;

	case MODE_TOOLTIPS:
		highlightBlockToolTipsRule(tx);
		break;

	default:
		;
	}

	if (highlightColors.modalMotionColors &&
	        (m_highlightMode == MODE_FANUC || m_highlightMode == MODE_LINUXCNC)) {
		highlightModalMotion(tx);
	}
}

void Highlighter::highlightModalMotion(const QString& text)
{
	enum Motion { NoMotion, Rapid, Linear, ClockwiseArc, CounterclockwiseArc };
	const int previous = previousBlockState();
	int motion = previous < 0 ? NoMotion : previous >> 16;
	int commentDepth = previous < 0 ? 0 : previous & 0xffff;
	int bracketDepth = 0;
	QString code = text;
	QString macroCode = text;
	QList<QPair<int, int>> comments;

	for (int i = 0; i < text.size();) {
		const QChar ch = text.at(i);

		if (commentDepth || ch == QChar('(')) {
			const int start = i;

			while (i < text.size()) {
				if (text.at(i) == QChar('(')) {
					commentDepth++;
				} else if (text.at(i) == QChar(')')) {
					commentDepth--;
					if (commentDepth == 0) {
						i++;
						break;
					}
				}
				i++;
			}

			comments.append(qMakePair(start, i - start));
			for (int j = start; j < i; j++) {
				code[j] = QChar(' ');
				macroCode[j] = QChar(' ');
			}
			continue;
		}

		if (ch == QChar(';')) {
			comments.append(qMakePair(i, int(text.size()) - i));
			for (int j = i; j < text.size(); j++) {
				code[j] = QChar(' ');
				macroCode[j] = QChar(' ');
			}
			break;
		}

		if (ch == QChar('\'') || ch == QChar('"')) {
			const int start = i++;
			while (i < text.size() && text.at(i) != ch) i++;
			if (i < text.size()) i++;
			comments.append(qMakePair(start, i - start));
			for (int j = start; j < i; j++) {
				code[j] = QChar(' ');
				macroCode[j] = QChar(' ');
			}
			continue;
		}

		if (ch == QChar('[')) {
			bracketDepth++;
		} else if (ch == QChar(']') && bracketDepth > 0) {
			bracketDepth--;
			code[i] = QChar(' ');
		} else if (bracketDepth > 0) {
			code[i] = QChar(' ');
		}
		i++;
	}

	static const QRegularExpression wordPattern(
	    QStringLiteral("(?<![A-Z_#])([A-Z])[ \\t]*(?:([+-]?(?:[0-9]+(?:\\.[0-9]*)?|\\.[0-9]+))|(?=[#\\[]))"),
	    QRegularExpression::CaseInsensitiveOption);
	auto matches = wordPattern.globalMatch(code);
	bool axis = false;
	bool arcCenter = false;
	bool explicitMotion = false;
	bool nonMotionCoordinates = false;

	while (matches.hasNext()) {
		const auto match = matches.next();
		const QChar address = match.captured(1).at(0).toUpper();

		if (QStringLiteral("XYZABCUVW").contains(address)) {
			axis = true;
		} else if (QStringLiteral("IJK").contains(address)) {
			arcCenter = true;
		} else if (address == QChar('G') && !match.captured(2).isEmpty()) {
			const double g = match.captured(2).toDouble();

			if (g == 0 || g == 1 || g == 2 || g == 3) {
				motion = int(g) + Rapid;
				explicitMotion = true;
			} else if ((g > 0 && g < 4) || (g >= 5 && g < 6) || g == 12 || g == 13 ||
			           (g >= 31 && g < 36) || (g >= 38 && g < 39) || (g >= 70 && g < 90)) {
				motion = NoMotion;
				explicitMotion = false;
			} else if (g == 4 || g == 10 || g == 28 || g == 30 || g == 52 || g == 92) {
				nonMotionCoordinates = true;
			}
		} else if (address == QChar('M') && !match.captured(2).isEmpty()) {
			const double m = match.captured(2).toDouble();
			if (m == 2 || m == 30) motion = NoMotion;
		}
	}

	setCurrentBlockState((motion << 16) | qMin(commentDepth, 0xffff));

	if (motion != NoMotion && !nonMotionCoordinates &&
	        (explicitMotion || axis || (arcCenter && (motion == ClockwiseArc || motion == CounterclockwiseArc)))) {
		int color = highlightColors.rapidColor;
		switch (motion) {
		case Linear: color = highlightColors.linearColor; break;
		case ClockwiseArc: color = highlightColors.clockwiseArcColor; break;
		case CounterclockwiseArc: color = highlightColors.counterclockwiseArcColor; break;
		default: break;
		}

		QTextCharFormat motionFormat;
		motionFormat.setForeground(QColor(color));
		setFormat(0, text.size(), motionFormat);

		for (const auto& rule : macroHighlightRules) {
			auto matches = rule.pattern.globalMatch(macroCode);
			while (matches.hasNext()) {
				const auto match = matches.next();
				setFormat(match.capturedStart(), match.capturedLength(), rule.format);
			}
		}
	}

	for (const auto& comment : comments) {
		setFormat(comment.first, comment.second, commentFormat);
	}
}

void Highlighter::highlightBlockCommon(const QString& tx)
{
	foreach (HighlightingRule rule, highlightRules) {
		auto match = rule.pattern.match(tx);

		while (match.hasMatch()) {
			setFormat(match.capturedStart(), match.capturedLength(), rule.format);
			match = rule.pattern.match(tx, match.capturedEnd());
		}
	}

	foreach (const ProgNameHighlightingRule& progRule, progNameHighlightRules) {
		auto match = progRule.pattern.match(tx);

		while (match.hasMatch()) {
			setFormat(match.capturedStart(), match.capturedLength(), progRule.format);
			match = progRule.pattern.match(tx, match.capturedEnd());
		}
	}

	setCurrentBlockState(0);
	QRegularExpressionMatch matchStart;

	if (previousBlockState() < 0 || (previousBlockState() & 0xffff) == 0) {
		matchStart = commentStartExpression.match(tx);
	}

	while (matchStart.hasMatch()) {
		int startIndex = matchStart.capturedStart();
		auto matchEnd = commentEndExpression.match(tx, startIndex);

		if (!matchEnd.hasMatch()) {
			setCurrentBlockState(1);
			setFormat(startIndex, tx.length() - startIndex, commentFormat);
			return;
		}

		setFormat(startIndex, matchEnd.capturedEnd() - startIndex, commentFormat);
		matchStart = commentStartExpression.match(tx, matchEnd.capturedEnd());
	}
}

//**************************************************************************************************
// FANUC
//**************************************************************************************************

void Highlighter::highlightBlockFanucRule(const QString& tx)
{
	int pos, count;
	int sellen;
	QChar ch;
	QString address, val;
	QTextCharFormat format;

	format.setFontWeight(font.weight());
	pos = 0;

	highlightBlockCommon(tx);

	while (pos < tx.length()) {
		ch = tx.at(pos).toUpper();
		sellen = 1;

		while (true) {
			if (ch == QChar('(')) {
				count = 1;

				do {
					if ((pos + sellen) >= tx.length()) {
						sellen = (tx.length() - pos);
						break;
					}

					ch = tx.at(pos + sellen).toUpper();
					sellen++;

					if (ch == QChar('(')) {
						count++;
					} else if (ch == QChar(')')) {
						count--;
					}

				} while (count > 0);

				setFormat(pos, sellen, highlightColors.commentColor);
				break;
			}

			//***********************************************************************

			if ((ch >= QChar('A') && ch <= QChar('Z')) || (ch == QChar('#')) || (ch == QChar('@')) || (ch == QChar('_'))) {
				address = "";

				do {
					address.append(ch);

					if ((address.length() + pos) >= tx.length()) {
						break;
					}

					ch = tx.at(address.length() + pos).toUpper();
				} while ((ch >= QChar('A') && ch <= QChar('Z')) || (ch == QChar('_')));

				sellen = address.length();

				val = "";

				while ((ch >= QChar('0') && ch <= QChar('9')) || (ch == QChar('.')) || (((ch == QChar('-') || (ch == QChar('+'))))
				        && (sellen == 1))) {
					val.append(ch);

					if ((sellen + val.length() + pos) >= tx.length()) {
						break;
					}

					ch = tx.at(sellen + val.length() + pos).toUpper();
				}

				sellen = address.length() + val.length();

				if (address.length() > 1) {
					break;
				} else {
					if (tx.isEmpty()) {
						break;
					}

					ch = address.at(0);

					switch (ch.toLatin1()) {
					case 'G':
						format.setForeground(QColor(highlightColors.gColor));
						setFormat(pos, sellen, format);
						break;

					case 'M':
						format.setForeground(QColor(highlightColors.mColor));
						setFormat(pos, sellen, format);
						break;

					case 'N':
						format.setForeground(QColor(highlightColors.nColor));
						setFormat(pos, sellen, format);
						break;

					case 'L':
						format.setForeground(QColor(highlightColors.lColor));
						setFormat(pos, sellen, format);
						break;

					case 'A':
						format.setForeground(QColor(highlightColors.aColor));
						setFormat(pos, sellen, format);
						break;

					case 'B':
						format.setForeground(QColor(highlightColors.bColor));
						setFormat(pos, sellen, format);
						break;

					case 'Z':
						format.setForeground(QColor(highlightColors.zColor));
						setFormat(pos, sellen, format);
						break;

					case 'F':
					case 'S':
						format.setForeground(QColor(highlightColors.fsColor));
						setFormat(pos, sellen, format);
						break;

					case 'D':
					case 'H':
					case 'T':
						format.setForeground(QColor(highlightColors.dhtColor));
						setFormat(pos, sellen, format);
						break;

					case 'R':
					case 'Q':
					case '#':
						format.setForeground(QColor(highlightColors.rColor));
						setFormat(pos, sellen, format);
						break;

					case 'C':
					case '@':
					case 'V':
					case 'E':
					case 'I':
					case 'J':
					case 'K':
					case 'P':
					case 'X':
					case 'Y':
					case 'U':
					case 'W':
						format.setForeground(QColor(highlightColors.defaultColor));
						setFormat(pos, sellen, format);
						break;

					default:
						;
					}

					break;
				}

				break;
			}

			//***********************************************************************

			if ((ch == QChar('/')) || (ch == QChar('*')) || (ch == QChar('-')) || (ch == QChar('+')) || (ch == QChar('='))) {
				format.setForeground(QColor(highlightColors.operatorColor));
				setFormat(pos, sellen, format);
				break;
			}

			//***********************************************************************

			if ((ch == QChar('[')) || (ch == QChar(']')) || (ch == QChar(',')) || (ch == QChar('{')) || (ch == QChar('}'))) {
				format.setForeground(QColor(highlightColors.operatorColor));
				setFormat(pos, sellen, format);
				break;
			}

			//***********************************************************************

			if ((ch == QChar('"')) || (ch == QChar('\''))) {
				do {
					sellen++;

					if ((pos + sellen) >= tx.length()) {
						break;
					}

					ch = tx.at(sellen + pos).toUpper();

				} while (!((ch == QChar('"')) || (ch == QChar('\'')) || ((pos + sellen) >= tx.length())));

				sellen++;
				format.setForeground(QColor(highlightColors.commentColor));
				setFormat(pos, sellen, format);
				break;
			}

			break;
		}

		format.setForeground(QColor(highlightColors.defaultColor));
		format.setFontWeight(font.weight());
		pos = pos + sellen;
		format.setFontWeight(font.weight());
	}
}

//**************************************************************************************************
// SINUMERIK 810D-840D
//**************************************************************************************************

void Highlighter::highlightBlockSinuRule(const QString& tx)
{
	int pos;
	int sellen;
	QChar ch;
	QString address, val;
	QTextCharFormat format;

	format.setFontWeight(font.weight());
	pos = 0;

	highlightBlockCommon(tx);

	while (pos < tx.length()) {

		ch = tx.at(pos).toUpper();
		sellen = 1;

		while (true) {
			if (ch == QChar(';')) {
				if (tx.length() >= (pos + 2))
					if (tx.at(pos + 1) == QChar('$')) {
						break;
					}

				sellen = (tx.length() - pos);
				format.setForeground(QColor(highlightColors.commentColor));
				setFormat(pos, sellen, format);
				break;
			}

			//***********************************************************************

			if ((ch >= QChar('A') && ch <= QChar('Z')) || (ch == QChar('_'))) {
				address = "";

				do {
					address.append(ch);

					if ((address.length() + pos) >= tx.length()) {
						break;
					}

					ch = tx.at(address.length() + pos).toUpper().toUpper();

				} while ((ch >= QChar('A') && ch <= QChar('Z')) || (ch == QChar('_')));

				sellen = address.length();

				val = "";

				while ((ch >= QChar('A') && ch <= QChar('Z')) || (ch >= QChar('0') && ch <= QChar('9')) || (ch == QChar('.'))
				        || (((ch == QChar('-')) || (ch == QChar('+'))) && (sellen == 1))) {
					val.append(ch);

					if ((sellen + val.length() + pos) >= tx.length()) {
						break;
					}

					ch = tx.at(sellen + val.length() + pos).toUpper();

					if (ch == QChar(':')) {
						format.setForeground(QColor(highlightColors.keyWordColor));
						format.setFontWeight(QFont::Bold);
						sellen = address.length() + 1;
						break;
					}
				}

				address = address + val;
				sellen = address.length();

				if (address.contains(QRegularExpression("[A-Z_]{2,}"))) {
					if (ch == QChar(':')) {
						format.setForeground(QColor(highlightColors.keyWordColor));
						format.setFontWeight(QFont::Bold);
						setFormat(pos, sellen, format);
					}

					if (ch == QChar('(')) {
						format.setForeground(QColor(highlightColors.macroColor));
						format.setFontWeight(font.weight());
						setFormat(pos, sellen, format);
					}

					pos = pos + sellen;
					sellen = 0;
					break;

				} else {
					if (tx.isEmpty()) {
						break;
					}

					ch = address.at(0);

					switch (ch.toLatin1()) {
					case 'G':
						format.setForeground(QColor(highlightColors.gColor));
						setFormat(pos, sellen, format);
						break;

					case 'M':
						format.setForeground(QColor(highlightColors.mColor));
						setFormat(pos, sellen, format);
						break;

					case 'N':
						format.setForeground(QColor(highlightColors.nColor));
						setFormat(pos, sellen, format);
						break;

					case 'L':
						format.setForeground(QColor(highlightColors.lColor));
						setFormat(pos, sellen, format);
						break;

					case 'A':
						format.setForeground(QColor(highlightColors.aColor));
						setFormat(pos, sellen, format);
						break;

					case 'B':
						format.setForeground(QColor(highlightColors.bColor));
						setFormat(pos, sellen, format);
						break;

					case 'Z':
						format.setForeground(QColor(highlightColors.zColor));
						setFormat(pos, sellen, format);
						break;

					case 'F':
					case 'S':
						format.setForeground(QColor(highlightColors.fsColor));
						setFormat(pos, sellen, format);
						break;

					case 'D':
					case 'T':
						format.setForeground(QColor(highlightColors.dhtColor));
						setFormat(pos, sellen, format);
						break;

					case 'R':
						format.setForeground(QColor(highlightColors.rColor));
						setFormat(pos, sellen, format);
						break;

					case '#':
					case 'Q':
					case 'V':
					case '@':
					case 'C':
					case 'E':
					case 'H':
					case 'I':
					case 'J':
					case 'K':
					case 'P':
					case 'X':
					case 'Y':
					case 'U':
					case 'W':
						format.setForeground(QColor(highlightColors.defaultColor));
						setFormat(pos, sellen, format);
						break;

					default :
						;
					}

					break;
				}

				break;
			}

			//***********************************************************************

			if ((ch == QChar('/')) || (ch == QChar('*')) || (ch == QChar('-')) || (ch == QChar('+')) || (ch == QChar('<'))
			        || (ch == QChar('>')) || (ch == QChar('='))) {
				format.setForeground(QColor(highlightColors.operatorColor));
				setFormat(pos, sellen, format);
				break;
			}

			//***********************************************************************

			if ((ch == QChar('[')) || (ch == QChar(']')) || (ch == QChar(',')) || (ch == QChar('{')) || (ch == QChar('}'))
			        || (ch == QChar('(')) || (ch == QChar(')'))) {
				format.setForeground(QColor(highlightColors.operatorColor));
				setFormat(pos, sellen, format);
				break;
			}

			//***********************************************************************

			if ((ch == QChar('"')) || (ch == QChar('\''))) {
				do {
					sellen++;

					if ((pos + sellen) >= tx.length()) {
						break;
					}

					ch = tx.at(sellen + pos).toUpper();

				} while (!((ch == QChar('"')) || (ch == QChar('\'')) || ((pos + sellen) >= tx.length())));

				sellen++;
				format.setForeground(QColor(highlightColors.commentColor));
				setFormat(pos, sellen, format);
				break;
			}

			break;
		}

		format.setForeground(QColor(highlightColors.defaultColor));
		format.setFontWeight(font.weight());
		pos = pos + sellen;
	}
}

//**************************************************************************************************
// OKUMA OSP
//**************************************************************************************************

void Highlighter::highlightBlockOkumaRule(const QString& tx)
{
	int pos, count;
	int sellen;
	QChar ch;
	QString address, val;
	QTextCharFormat format;

	format.setFontWeight(font.weight());
	pos = 0;

	highlightBlockCommon(tx);

	while (pos < tx.length()) {
		ch = tx.at(pos).toUpper();
		sellen = 1;

		while (true) {
			if (ch == QChar('(')) {
				count = 1;

				do {
					if ((pos + sellen) >= tx.length()) {
						sellen = (tx.length() - pos);
						break;
					}

					ch = tx.at(pos + sellen).toUpper();
					sellen++;

					if (ch == QChar('(')) {
						count++;
					} else if (ch == QChar(')')) {
						count--;
					}

				} while (count > 0);

				setFormat(pos, sellen, highlightColors.commentColor);
				break;
			}

			//***********************************************************************

			if ((ch >= QChar('A') && ch <= QChar('Z')) || (ch == QChar('_'))) {
				address = "";

				do {
					address.append(ch);

					if ((address.length() + pos) >= tx.length()) {
						break;
					}

					ch = tx.at(address.length() + pos).toUpper();

				} while ((ch >= QChar('A') && ch <= QChar('Z')) || (ch == QChar('_')));

				sellen = address.length();

				val = "";

				while ((ch >= QChar('A') && ch <= QChar('Z')) || (ch >= QChar('0') && ch <= QChar('9')) || (ch == QChar('.'))
				        || (((ch == QChar('-')) || (ch == QChar('+'))) && (sellen == 1))) {
					val.append(ch);

					if ((sellen + val.length() + pos) >= tx.length()) {
						break;
					}

					ch = tx.at(sellen + val.length() + pos).toUpper();

					if (ch == QChar(':')) {
						format.setForeground(QColor(highlightColors.keyWordColor));
						format.setFontWeight(QFont::Bold);
						sellen = address.length() + 1;
						break;
					}
				}

				address = address + val;
				sellen = address.length();

				if (address.contains(QRegularExpression("[A-Z_]{2,}"))) {
					pos = pos + sellen;
					sellen = 0;
					break;
				} else {
					if (tx.isEmpty()) {
						break;
					}

					ch = address.at(0);

					switch (ch.toLatin1()) {
					case 'G':
						format.setForeground(QColor(highlightColors.gColor));
						setFormat(pos, sellen, format);
						break;

					case 'M':
						format.setForeground(QColor(highlightColors.mColor));
						setFormat(pos, sellen, format);
						break;

					case 'N':
						format.setForeground(QColor(highlightColors.nColor));
						setFormat(pos, sellen, format);
						break;

					case 'L':
						format.setForeground(QColor(highlightColors.lColor));
						setFormat(pos, sellen, format);
						break;

					case 'A':
						format.setForeground(QColor(highlightColors.aColor));
						setFormat(pos, sellen, format);
						break;

					case 'B':
						format.setForeground(QColor(highlightColors.bColor));
						setFormat(pos, sellen, format);
						break;

					case 'Z':
						format.setForeground(QColor(highlightColors.zColor));
						setFormat(pos, sellen, format);
						break;

					case 'F':
					case 'S':
						format.setForeground(QColor(highlightColors.fsColor));
						setFormat(pos, sellen, format);
						break;

					case 'D':
					case 'H':
					case 'T':
						format.setForeground(QColor(highlightColors.dhtColor));
						setFormat(pos, sellen, format);
						break;

					case 'Q':
					case 'R':
					case 'V':
						format.setForeground(QColor(highlightColors.rColor));
						setFormat(pos, sellen, format);
						break;

					case 'C':
					case '#':
					case '@':
					case 'E':
					case 'I':
					case 'J':
					case 'K':
					case 'P':
					case 'X':
					case 'Y':
					case 'U':
					case 'W':
						format.setForeground(QColor(highlightColors.defaultColor));
						setFormat(pos, sellen, format);
						break;

					default:
						;
					}

					break;
				}

				break;
			}

			//***********************************************************************

			if ((ch == QChar('/')) || (ch == QChar('*')) || (ch == QChar('-')) || (ch == QChar('+')) || (ch == QChar('<'))
			        || (ch == QChar('>')) || (ch == QChar('='))) {
				format.setForeground(QColor(highlightColors.operatorColor));
				setFormat(pos, sellen, format);
				break;
			}

			//***********************************************************************

			if ((ch == QChar('[')) || (ch == QChar(']')) || (ch == QChar(',')) || (ch == QChar('{')) || (ch == QChar('}'))) {
				format.setForeground(QColor(highlightColors.operatorColor));
				setFormat(pos, sellen, format);
				break;
			}

			//***********************************************************************

			if ((ch == QChar('"')) || (ch == QChar('\''))) {
				do {
					sellen++;

					if ((pos + sellen) >= tx.length()) {
						break;
					}

					ch = tx.at(sellen + pos).toUpper();

				} while (!((ch == QChar('"')) || (ch == QChar('\'')) || ((pos + sellen) >= tx.length())));

				sellen++;
				format.setForeground(QColor(highlightColors.commentColor));
				setFormat(pos, sellen, format);
				break;
			}

			break;
		}

		format.setForeground(QColor(highlightColors.defaultColor));
		format.setFontWeight(font.weight());
		pos = pos + sellen;
	}
}

//**************************************************************************************************
// SINUMERIK OLD 810-880
//**************************************************************************************************

void Highlighter::highlightBlockSinuOldRule(const QString& tx)
{
	int pos, count;
	int sellen;
	QChar ch;
	QString address, val;
	QTextCharFormat format;

	format.setFontWeight(font.weight());
	pos = 0;

	highlightBlockCommon(tx);

	while (pos < tx.length()) {

		ch = tx.at(pos).toUpper();
		sellen = 1;

		while (true) {
			if (ch == QChar('(')) {
				count = 1;

				do {
					if ((pos + sellen) >= tx.length()) {
						sellen = (tx.length() - pos);
						break;
					}

					ch = tx.at(pos + sellen).toUpper();
					sellen++;

					if (ch == QChar('(')) {
						count++;
					} else if (ch == QChar(')')) {
						count--;
					}

				} while (count > 0);

				setFormat(pos, sellen, highlightColors.commentColor);
				break;
			}

			//***********************************************************************

			if ((ch >= QChar('A') && ch <= QChar('Z')) || (ch == QChar('_'))) {
				address = "";

				do {
					address.append(ch);

					if ((address.length() + pos) >= tx.length()) {
						break;
					}

					ch = tx.at(address.length() + pos).toUpper();
				} while ((ch >= QChar('A') && ch <= QChar('Z')) || (ch == QChar('_')));

				sellen = address.length();

				val = "";

				while ((ch >= QChar('0') && ch <= QChar('9')) || (ch == QChar('.')) || (((ch == QChar('-')) || (ch == QChar('+')))
				        && (sellen == 1))) {
					val.append(ch);

					if ((sellen + val.length() + pos) >= tx.length()) {
						break;
					}

					ch = tx.at(sellen + val.length() + pos).toUpper();
				}

				sellen = address.length() + val.length();

				if (address.length() > 1) {
					break;
				} else {
					if (tx.isEmpty()) {
						break;
					}

					ch = address.at(0);

					switch (ch.toLatin1()) {
					case 'G':
						format.setForeground(QColor(highlightColors.gColor));
						setFormat(pos, sellen, format);
						break;

					case 'M':
						format.setForeground(QColor(highlightColors.mColor));
						setFormat(pos, sellen, format);
						break;

					case 'N':
						format.setForeground(QColor(highlightColors.nColor));
						setFormat(pos, sellen, format);
						break;

					case 'L':
						format.setForeground(QColor(highlightColors.lColor));
						setFormat(pos, sellen, format);
						break;

					case 'A':
						format.setForeground(QColor(highlightColors.aColor));
						setFormat(pos, sellen, format);
						break;

					case 'B':
						format.setForeground(QColor(highlightColors.bColor));
						setFormat(pos, sellen, format);
						break;

					case 'Z':
						format.setForeground(QColor(highlightColors.zColor));
						setFormat(pos, sellen, format);
						break;

					case 'F':
					case 'S':
						format.setForeground(QColor(highlightColors.fsColor));
						setFormat(pos, sellen, format);
						break;

					case 'D':
					case 'H':
					case 'T':
						format.setForeground(QColor(highlightColors.dhtColor));
						setFormat(pos, sellen, format);
						break;

					case 'K':
					case 'R':
						format.setForeground(QColor(highlightColors.rColor));
						setFormat(pos, sellen, format);
						break;

					case 'C':
					case 'Q':
					case '#':
					case 'V':
					case 'E':
					case 'I':
					case 'J':
					case 'P':
					case 'X':
					case 'Y':
					case 'U':
					case 'W':
						format.setForeground(QColor(highlightColors.defaultColor));
						setFormat(pos, sellen, format);
						break;

					default:
						;
					}

					break;
				}

				break;
			}

			//***********************************************************************

			if ((ch == QChar('/')) || (ch == QChar('*')) || (ch == QChar('-')) || (ch == QChar('+')) || (ch == QChar('<'))
			        || (ch == QChar('>')) || (ch == QChar('='))) {
				format.setForeground(QColor(highlightColors.operatorColor));
				setFormat(pos, sellen, format);
				break;
			}

			//***********************************************************************

			if ((ch == QChar('[')) || (ch == QChar(']')) || (ch == QChar(',')) || (ch == QChar('{')) || (ch == QChar('}'))) {
				format.setForeground(QColor(highlightColors.operatorColor));
				setFormat(pos, sellen, format);
				break;
			}

			//***********************************************************************

			if ((ch == QChar('"')) || (ch == QChar('\''))) {
				do {
					sellen++;

					if ((pos + sellen) >= tx.length()) {
						break;
					}

					ch = tx.at(sellen + pos).toUpper();

				} while (!((ch == QChar('"')) || (ch == QChar('\'')) || ((pos + sellen) >= tx.length())));

				sellen++;
				format.setForeground(QColor(highlightColors.commentColor));
				setFormat(pos, sellen, format);
				break;
			}

			break;

		}

		format.setForeground(QColor(highlightColors.defaultColor));
		format.setFontWeight(font.weight());
		pos = pos + sellen;
		format.setFontWeight(font.weight());
	}
}

//**************************************************************************************************
// HEIDENHAIN DIALOG
//**************************************************************************************************

void Highlighter::highlightBlockHeidRule(const QString& tx)
{
	int pos;
	int sellen;
	QChar ch;
	QString address, val;
	QTextCharFormat format;

	format.setFontWeight(font.weight());
	pos = 0;

	highlightBlockCommon(tx);

	while (pos < tx.length()) {
		ch = tx.at(pos).toUpper();
		sellen = 1;

		while (true) {
			if (ch == QChar(';')) {
				if (tx.length() >= (pos + 2))
					if (tx.at(pos + 1) == QChar('$')) {
						break;
					}

				sellen = (tx.length() - pos);
				format.setForeground(QColor(highlightColors.commentColor));
				setFormat(pos, sellen, format);
				break;
			}

			//***********************************************************************

			if ((ch >= QChar('A') && ch <= QChar('Z')) || (ch == QChar('_'))) {
				address = "";

				do {
					address.append(ch);

					if ((address.length() + pos) >= tx.length()) {
						break;
					}

					ch = tx.at(address.length() + pos).toUpper();
				} while ((ch >= QChar('A') && ch <= QChar('Z')) || (ch == QChar('_')));

				sellen = address.length();

				val = "";

				while ((ch >= QChar('A') && ch <= QChar('Z')) || (ch >= QChar('0') && ch <= QChar('9')) || (ch == QChar('.'))
				        || (((ch == QChar('-')) || (ch == QChar('+'))) && (sellen == 1))) {
					val.append(ch);

					if ((sellen + val.length() + pos) >= tx.length()) {
						break;
					}

					ch = tx.at(sellen + val.length() + pos).toUpper();

					if (ch == QChar(':')) {
						format.setForeground(QColor(highlightColors.keyWordColor));
						format.setFontWeight(QFont::Bold);
						sellen = address.length() + 1;
						break;
					}
				}

				address = address + val;
				sellen = address.length();

				if (address.contains(QRegularExpression("[A-Z_]{2,}"))) {
					if (ch == QChar(':')) {
						format.setForeground(QColor(highlightColors.keyWordColor));
						format.setFontWeight(QFont::Bold);
						setFormat(pos, sellen, format);
					}

					if (ch == QChar('(')) {
						format.setForeground(QColor(highlightColors.macroColor));
						format.setFontWeight(font.weight());
						setFormat(pos, sellen, format);
					}

					pos = pos + sellen;
					sellen = 0;
					break;

				} else {
					if (tx.isEmpty()) {
						break;
					}

					ch = address.at(0);

					switch (ch.toLatin1()) {
					case 'L':
						format.setForeground(QColor(highlightColors.gColor));
						setFormat(pos, sellen, format);
						break;

					case 'M':
						format.setForeground(QColor(highlightColors.mColor));
						setFormat(pos, sellen, format);
						break;

					case 'N':
						format.setForeground(QColor(highlightColors.nColor));
						setFormat(pos, sellen, format);
						break;

					case 'R':
						format.setForeground(QColor(highlightColors.lColor));
						setFormat(pos, sellen, format);
						break;

					case 'A':
						format.setForeground(QColor(highlightColors.aColor));
						setFormat(pos, sellen, format);
						break;

					case 'B':
						format.setForeground(QColor(highlightColors.bColor));
						setFormat(pos, sellen, format);
						break;

					case 'Z':
						format.setForeground(QColor(highlightColors.zColor));
						setFormat(pos, sellen, format);
						break;

					case 'F':
					case 'S':
						format.setForeground(QColor(highlightColors.fsColor));
						setFormat(pos, sellen, format);
						break;

					case 'D':
					case 'T':
						format.setForeground(QColor(highlightColors.dhtColor));
						setFormat(pos, sellen, format);
						break;

					case 'Q':
						format.setForeground(QColor(highlightColors.rColor));
						setFormat(pos, sellen, format);
						break;

					case '#':
					case 'G':
					case 'V':
					case '@':
					case 'C':
					case 'E':
					case 'H':
					case 'I':
					case 'J':
					case 'K':
					case 'P':
					case 'X':
					case 'Y':
					case 'U':
					case 'W':
						format.setForeground(QColor(highlightColors.defaultColor));
						setFormat(pos, sellen, format);
						break;

					default:
						;
					}

					break;
				}

				break;
			}

			//***********************************************************************

			if ((ch == QChar('/')) || (ch == QChar('*')) || (ch == QChar('-')) || (ch == QChar('+')) || (ch == QChar('<'))
			        || (ch == QChar('>')) || (ch == QChar('='))) {
				format.setForeground(QColor(highlightColors.operatorColor));
				setFormat(pos, sellen, format);
				break;
			}

			//***********************************************************************

			if ((ch == QChar('[')) || (ch == QChar(']')) || (ch == QChar(',')) || (ch == QChar('{')) || (ch == QChar('}'))
			        || (ch == QChar('(')) || (ch == QChar(')'))) {
				format.setForeground(QColor(highlightColors.operatorColor));
				setFormat(pos, sellen, format);
				break;
			}

			//***********************************************************************

			if ((ch == QChar('"')) || (ch == QChar('\''))) {
				do {
					sellen++;

					if ((pos + sellen) >= tx.length()) {
						break;
					}

					ch = tx.at(sellen + pos).toUpper();

				} while (!((ch == QChar('"')) || (ch == QChar('\'')) || ((pos + sellen) >= tx.length())));

				sellen++;
				format.setForeground(QColor(highlightColors.commentColor));
				setFormat(pos, sellen, format);
				break;
			}

			break;
		}

		format.setForeground(QColor(highlightColors.defaultColor));
		format.setFontWeight(font.weight());
		pos = pos + sellen;
	}
}

//**************************************************************************************************
// HEIDENHAIN ISO
//**************************************************************************************************

void Highlighter::highlightBlockHeidIsoRule(const QString& tx)
{
	int pos;
	int sellen;
	QChar ch;
	QString address, val;
	QTextCharFormat format;

	format.setFontWeight(font.weight());
	pos = 0;

	highlightBlockCommon(tx);

	while (pos < tx.length()) {
		ch = tx.at(pos).toUpper();
		sellen = 1;

		while (true) {
			if (ch == QChar(';')) {
				if (tx.length() >= (pos + 2))
					if (tx.at(pos + 1) == QChar('$')) {
						break;
					}

				sellen = (tx.length() - pos);
				format.setForeground(QColor(highlightColors.commentColor));
				setFormat(pos, sellen, format);
				break;
			}

			//***********************************************************************

			if ((ch >= QChar('A') && ch <= QChar('Z')) || (ch == QChar('_'))) {
				address = "";

				do {
					address.append(ch);

					if ((address.length() + pos) >= tx.length()) {
						break;
					}

					ch = tx.at(address.length() + pos).toUpper();

				} while ((ch >= QChar('A') && ch <= QChar('Z')) || (ch == QChar('_')));

				sellen = address.length();

				val = "";

				while ((ch >= QChar('A') && ch <= QChar('Z')) || (ch >= QChar('0') && ch <= QChar('9')) || (ch == QChar('.'))
				        || (((ch == QChar('-')) || (ch == QChar('+'))) && (sellen == 1))) {
					val.append(ch);

					if ((sellen + val.length() + pos) >= tx.length()) {
						break;
					}

					ch = tx.at(sellen + val.length() + pos).toUpper();

					if (ch == QChar(':')) {
						format.setForeground(QColor(highlightColors.keyWordColor));
						format.setFontWeight(QFont::Bold);
						sellen = address.length() + 1;
						break;
					}
				}

				address = address + val;
				sellen = address.length();

				if (address.contains(QRegularExpression("[A-Z_]{2,}"))) {
					if (ch == QChar(':')) {
						format.setForeground(QColor(highlightColors.keyWordColor));
						format.setFontWeight(QFont::Bold);
						setFormat(pos, sellen, format);
					}

					if (ch == QChar('(')) {
						format.setForeground(QColor(highlightColors.macroColor));
						format.setFontWeight(font.weight());
						setFormat(pos, sellen, format);
					}

					pos = pos + sellen;
					sellen = 0;
					break;
				} else {
					if (tx.isEmpty()) {
						break;
					}

					ch = address.at(0);

					switch (ch.toLatin1()) {
					case 'G':
						format.setForeground(QColor(highlightColors.gColor));
						setFormat(pos, sellen, format);
						break;

					case 'M':
						format.setForeground(QColor(highlightColors.mColor));
						setFormat(pos, sellen, format);
						break;

					case 'N':
						format.setForeground(QColor(highlightColors.nColor));
						setFormat(pos, sellen, format);
						break;

					case 'L':
						format.setForeground(QColor(highlightColors.lColor));
						setFormat(pos, sellen, format);
						break;

					case 'A':
						format.setForeground(QColor(highlightColors.aColor));
						setFormat(pos, sellen, format);
						break;

					case 'B':
						format.setForeground(QColor(highlightColors.bColor));
						setFormat(pos, sellen, format);
						break;

					case 'Z':
						format.setForeground(QColor(highlightColors.zColor));
						setFormat(pos, sellen, format);
						break;

					case 'F':
					case 'S':
						format.setForeground(QColor(highlightColors.fsColor));
						setFormat(pos, sellen, format);
						break;

					case 'D':
					case 'T':
						format.setForeground(QColor(highlightColors.dhtColor));
						setFormat(pos, sellen, format);
						break;

					case 'Q':
						format.setForeground(QColor(highlightColors.rColor));
						setFormat(pos, sellen, format);
						break;

					case '#':
					case 'R':
					case 'V':
					case '@':
					case 'C':
					case 'E':
					case 'H':
					case 'I':
					case 'J':
					case 'K':
					case 'P':
					case 'X':
					case 'Y':
					case 'U':
					case 'W':
						format.setForeground(QColor(highlightColors.defaultColor));
						setFormat(pos, sellen, format);
						break;

					default:
						;
					}

					break;
				}

				break;
			}

			//***********************************************************************

			if ((ch == QChar('/')) || (ch == QChar('*')) || (ch == QChar('-')) || (ch == QChar('+')) || (ch == QChar('<'))
			        || (ch == QChar('>')) || (ch == QChar('='))) {
				format.setForeground(QColor(highlightColors.operatorColor));
				setFormat(pos, sellen, format);
				break;
			}

			//***********************************************************************

			if ((ch == QChar('[')) || (ch == QChar(']')) || (ch == QChar(',')) || (ch == QChar('{')) || (ch == QChar('}'))
			        || (ch == QChar('(')) || (ch == QChar(')'))) {
				format.setForeground(QColor(highlightColors.operatorColor));
				setFormat(pos, sellen, format);
				break;
			}

			//***********************************************************************

			if ((ch == QChar('"')) || (ch == QChar('\''))) {
				do {
					sellen++;

					if ((pos + sellen) >= tx.length()) {
						break;
					}

					ch = tx.at(sellen + pos).toUpper();

				} while (!((ch == QChar('"')) || (ch == QChar('\'')) || ((pos + sellen) >= tx.length())));

				sellen++;
				format.setForeground(QColor(highlightColors.commentColor));
				setFormat(pos, sellen, format);
				break;
			}

			break;
		}

		format.setForeground(QColor(highlightColors.defaultColor));
		format.setFontWeight(font.weight());
		pos = pos + sellen;
	}
}

//**************************************************************************************************
// TOOLTIPS
//**************************************************************************************************

void Highlighter::highlightBlockToolTipsRule(const QString& tx)
{
	QTextCharFormat format;
	HighlightingRule ruleP;

	format.setFontWeight(font.weight());

	keywordFormat.setForeground(QColor(highlightColors.macroColor));
	keywordFormat.setFontWeight(QFont::Bold);
	ruleP.pattern = QRegularExpression("^[A-Z@]{1,1}[A-Z0-9_.]{1,30}(=)");
	ruleP.format = keywordFormat;
	highlightRules.append(ruleP);

	keywordFormat.setForeground(QColor(highlightColors.mColor));
	keywordFormat.setFontWeight(font.weight());
	ruleP.pattern = QRegularExpression("(<br />)");
	ruleP.format = keywordFormat;
	highlightRules.append(ruleP);

	keywordFormat.setForeground(QColor(highlightColors.operatorColor));
	keywordFormat.setFontWeight(font.weight());
	ruleP.pattern = QRegularExpression("(=)");
	ruleP.format = keywordFormat;
	highlightRules.append(ruleP);

	keywordFormat.setForeground(QColor(highlightColors.gColor));
	keywordFormat.setFontWeight(font.weight());
	ruleP.pattern = QRegularExpression("([ \\t]-)[a-zA-Z0-9_.,://\\-+;[ \\t]\\(\\)]{1,}");
	ruleP.format = keywordFormat;
	highlightRules.append(ruleP);


	keywordFormat.setForeground(QColor(highlightColors.mColor));
	keywordFormat.setFontWeight(font.weight());
	ruleP.pattern = QRegularExpression("(<b>|<i>)[a-zA-Z0-9_.@=\\[\\] \\t]{1,30}(</b>|</i>)");
	ruleP.format = keywordFormat;
	highlightRules.append(ruleP);

	highlightBlockCommon(tx);
}

int autoDetectHighligthMode(const QString text)
{
	if (!text.isEmpty()) {
		if (text.contains(
		            QRegularExpression("[#]{1,1}[<]{1,1}\\b[A-Z_]{1,1}[A-Z0-9_]{1,}[A-Z_]{0,1}[A-Z0-9_-]{0,}\\b[>]{1,1}"))) {
			return MODE_LINUXCNC;
		}

		if (text.contains(
		            QRegularExpression("^(%_N_)[a-zA-Z0-9]{1,1}[a-zA-Z0-9_]{0,30}_(MPF|SPF|TEA|COM|PLC|DEF|INI)\\n"))
		        || text.contains(QRegularExpression("^;\\$PATH=/[A-Z0-9_//]{1,}\\n"))) {
			return MODE_SINUMERIK_840;
		}

		if (text.contains(
		            QRegularExpression("^\\$[A-Z]{1,1}[A-Z0-9_-]{1,}\\.(MIN|SSB|SDF|TOP|LIB|SUB|MSB)[%]{0,1}"))
		        || text.contains(
		            QRegularExpression("[A-Z]{1,1}[A-Z0-9_-]{1,}\\.(MIN|SSB|SDF|TOP|LIB|SUB|MSB)($|[ \\t])"))) {
			return MODE_OKUMA;
		}

		if (text.contains(QRegularExpression(":[0-9]{1,}"))
		        || text.contains(QRegularExpression("\\bO[0-9]{1,}\\b"))
		        || text.contains(QRegularExpression("(<)[\\w\\S]{1,}(>)"))) {
			return MODE_FANUC;
		}

		if (text.contains(QRegularExpression("^%PM"))) { // PHILIPS
			return MODE_PHILIPS;
		}

		if (text.contains(QRegularExpression("%\\b(MPF|SPF|TEA)[ \\t]{0,3}[0-9]{1,4}\\b"))) {
			return MODE_SINUMERIK;
		}

		if (text.contains(QRegularExpression("%[a-zA-Z0-9_]{1,30}([ \\t])"))) {
			return MODE_HEIDENHAIN_ISO;
		}

		if (text.contains(
		            QRegularExpression("(BEGIN|END)([ \\t]PGM[ \\t])[a-zA-Z0-9_-+*]{1,}([ \\t]MM|[ \\t]INCH)"))) {
			return MODE_HEIDENHAIN;
		}

		if (text.contains(
		            QRegularExpression("(\\[)(OKUMA|SINUMERIK|SINUMERIK_840|FANUC|PHILIPS|HEIDENHAIN|HEIDENHAIN_ISO)(\\])"))) { // TOOLTIPS
			return MODE_TOOLTIPS;
		}

		if (text.contains(QRegularExpression("N1O[0-9]{1,}"))) {
			return MODE_FANUC;
		}

	}

	return MODE_AUTO;
}

//**************************************************************************************************
// LinuxCNC
//**************************************************************************************************

void Highlighter::highlightBlockLinuxCNCRule(const QString& tx)
{
	int pos, count;
	int sellen;
	QChar ch;
	QString address, val;
	QTextCharFormat format;

	format.setFontWeight(font.weight());
	pos = 0;

	highlightBlockCommon(tx);

	while (pos < tx.length()) {
		ch = tx.at(pos).toUpper();
		sellen = 1;

		while (true) {
			if (ch == QChar(';')) {
				if (tx.length() >= (pos + 2))
					if (tx.at(pos + 1) == QChar('$')) {
						break;
					}

				sellen = (tx.length() - pos);
				format.setForeground(QColor(highlightColors.commentColor));
				setFormat(pos, sellen, format);
				break;
			}

			//***********************************************************************

			if (ch == QChar('(')) {
				count = 1;

				do {
					if ((pos + sellen) >= tx.length()) {
						sellen = (tx.length() - pos);
						break;
					}

					ch = tx.at(pos + sellen).toUpper();
					sellen++;

					if (ch == QChar('(')) {
						count++;
					} else if (ch == QChar(')')) {
						count--;
					}

				} while (count > 0);

				setFormat(pos, sellen, highlightColors.commentColor);
				break;
			}

			//***********************************************************************

			if ((ch >= QChar('A') && ch <= QChar('Z')) || (ch == QChar('_'))) {
				address = "";

				do {
					address.append(ch);

					if ((address.length() + pos) >= tx.length()) {
						break;
					}

					ch = tx.at(address.length() + pos).toUpper();

				} while ((ch >= QChar('A') && ch <= QChar('Z')) || (ch == QChar('_')));

				sellen = address.length();

				val = "";

				while ((ch >= QChar('A') && ch <= QChar('Z')) || (ch >= QChar('0') && ch <= QChar('9')) || (ch == QChar('.'))
				        || (((ch == QChar('-')) || (ch == QChar('+'))) && (sellen == 1))) {
					val.append(ch);

					if ((sellen + val.length() + pos) >= tx.length()) {
						break;
					}

					ch = tx.at(sellen + val.length() + pos).toUpper();

					if (ch == QChar(':')) {
						format.setForeground(QColor(highlightColors.keyWordColor));
						format.setFontWeight(QFont::Bold);
						sellen = address.length() + 1;
						break;
					}
				}

				address = address + val;
				sellen = address.length();

				if (address.contains(QRegularExpression("[A-Z_]{2,}"))) {
					pos = pos + sellen;
					sellen = 0;
					break;
				} else {
					if (tx.isEmpty()) {
						break;
					}

					ch = address.at(0);

					switch (ch.toLatin1()) {
					case 'G':
						format.setForeground(QColor(highlightColors.gColor));
						setFormat(pos, sellen, format);
						break;

					case 'M':
						format.setForeground(QColor(highlightColors.mColor));
						setFormat(pos, sellen, format);
						break;

					case 'N':
						format.setForeground(QColor(highlightColors.nColor));
						setFormat(pos, sellen, format);
						break;

					case 'L':
						format.setForeground(QColor(highlightColors.lColor));
						setFormat(pos, sellen, format);
						break;

					case 'A':
						format.setForeground(QColor(highlightColors.aColor));
						setFormat(pos, sellen, format);
						break;

					case 'B':
						format.setForeground(QColor(highlightColors.bColor));
						setFormat(pos, sellen, format);
						break;

					case 'Z':
						format.setForeground(QColor(highlightColors.zColor));
						setFormat(pos, sellen, format);
						break;

					case 'F':
					case 'S':
						format.setForeground(QColor(highlightColors.fsColor));
						setFormat(pos, sellen, format);
						break;

					case 'D':
					case 'H':
					case 'T':
						format.setForeground(QColor(highlightColors.dhtColor));
						setFormat(pos, sellen, format);
						break;

					case 'Q':
					case 'R':
					case 'V':
						format.setForeground(QColor(highlightColors.rColor));
						setFormat(pos, sellen, format);
						break;

					case 'C':
					case '#':
					case '@':
					case 'E':
					case 'I':
					case 'J':
					case 'K':
					case 'P':
					case 'X':
					case 'Y':
					case 'U':
					case 'W':
						format.setForeground(QColor(highlightColors.defaultColor));
						setFormat(pos, sellen, format);
						break;

					default:
						;
					}

					break;
				}

				break;
			}

			//***********************************************************************

			if ((ch == QChar('/')) || (ch == QChar('*')) || (ch == QChar('-')) || (ch == QChar('+')) || (ch == QChar('<'))
			        || (ch == QChar('>')) || (ch == QChar('='))) {
				format.setForeground(QColor(highlightColors.operatorColor));
				setFormat(pos, sellen, format);
				break;
			}

			//***********************************************************************

			if ((ch == QChar('[')) || (ch == QChar(']')) || (ch == QChar(',')) || (ch == QChar('{')) || (ch == QChar('}'))) {
				format.setForeground(QColor(highlightColors.operatorColor));
				setFormat(pos, sellen, format);
				break;
			}

			//***********************************************************************

			if ((ch == QChar('"')) || (ch == QChar('\''))) {
				do {
					sellen++;

					if ((pos + sellen) >= tx.length()) {
						break;
					}

					ch = tx.at(sellen + pos).toUpper();

				} while (!((ch == QChar('"')) || (ch == QChar('\'')) || ((pos + sellen) >= tx.length())));

				sellen++;
				format.setForeground(QColor(highlightColors.commentColor));
				setFormat(pos, sellen, format);
				break;
			}

			break;
		}

		format.setForeground(QColor(highlightColors.defaultColor));
		format.setFontWeight(font.weight());
		pos = pos + sellen;
	}
}
