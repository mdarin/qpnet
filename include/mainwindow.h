/*
  Copyright (C) 2007 Kochetkov Nikita <swappp at gmail dot com>

  This program is free software; you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation; either version 2 of the License, or
  (at your option) any later version.

  This program is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
  GNU General Public License for more details.

  You should have received a copy of the GNU General Public License
  along with this program; if not, write to the Free Software
  Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.
*/
#ifndef MAINWINDOW_H_
#define MAINWINDOW_H_

#include <QMainWindow>
#include <QSettings>
#include <QComboBox>
#include "document.h"
#include "modellingmanager.h"
#include "ui_mainwindow.h"

class QTreeView;
class QLabel;
class PropertiesDelegate;
class StatisticsModel;
class HistogramDelegate;
class Object;
class QTranslator;

class MainWindow : public QMainWindow
{
	Q_OBJECT
public:
	MainWindow();
	~MainWindow();
	Document* createDocument();
signals:
	void runingNet();
protected:
	void closeEvent(QCloseEvent *event);
	bool maybeSave();
private slots:
	void newFile();
	void open();
	bool save();
	bool saveAs();
	void exportToFile();
	void selectTool(QAction*);
	void objectsSelected();
	void stopNet();
	void runNet();
	void step();
	void resetNet();
	void slowRunNet();
	void cut();
	void copy();
	void paste();
	void deleteItems();
	void selectAll();
	void sceneScaleChanged(const QString &scale);
	void updateUi();
	void about();
	void netStoped();

	void selectIdleSkipMode(QAction*);
	void onLanguageChanged(QAction*);

	void transModeChanged(int index);

	//статистика
	void placeDoubleClicked(Place*);
	void onPlaceContextMenu(Place*);
	void onTransitionContextMenu(Transition*);
	void onStatsTreeContextMenu(const QPoint&);
	void onStatisticsContextMenu(const Place* p);
	void onStatisticsContextMenu(const Transition* t);

private:
	static void loadDocumentToWindow(QString fileName, MainWindow* window);///< Загрузить документ в окно
	//компиляция сети
	void readSettings();
	void writeSettings();
	QString strippedName(const QString &fullFileName);
	MainWindow *findMainWindow(const QString &fileName);
	
	Document m_document;
	ModellingManager m_manager;
	
	void createActions();
	void createToolBars();
	void createDockWindows();
	void createStatusBar();
	void disableEdit();
	void enableEdit();

	Ui::MainWindow ui;

	QGraphicsView *view;
	Scene *scene;
	QLabel *m_curStepLabel;

	QActionGroup* toolGroup;
	QAction* lastCheckedAction;
	QComboBox* scaleCombo;
	QLabel* transModeLabel;
	QComboBox* transModeCombo;
	QActionGroup* idleSkipGroup;
	
	QTreeView* propertyTree;
	QAbstractItemView::EditTriggers treeEditTreggers;
	PropertiesDelegate* propertyDelegate;
	
	//таймер для обновления информации о скорости выполнения
	QTimer *m_uiUpdateTimer;

	//статистика
	StatisticsModel* m_statisticsModel;
	HistogramDelegate* m_histDelegate;

	//перевод
	QTranslator* m_appTranslator;
	QTranslator* m_qtTranslator;
	static QString LANGUAGE_KEY;
	void retranslateTransModeToolbar();

	//настройки
	QSettings m_settings;

	void doStatisticsContextMenu(const Object* o, bool isPlace);
};
#endif /*MAINWINDOW_H_*/
