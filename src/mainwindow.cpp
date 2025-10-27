/*
  Copyright (C) 2008 Kochetkov Nikita <swappp at gmail dot com>
                     Shestakov Boris <melifaro_exo at rambler dot ru>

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
#include <QComboBox>
#include <QFileDialog>
#include <QCloseEvent>
#include <QTreeView>
#include <QMessageBox>
#include <QImageWriter>
#include <QClipboard>
#include <QDomDocument>
#include <QLabel>
#include <QMenu>
#include <QGraphicsWidget>
#include <QTranslator>
#include <QLibraryInfo>

#include "mainwindow.h"
#include "scene.h"
#include "transitions.h"
#include "place.h"
#include "properties.h"

#include "StatisticsModel.h"
#include "HistogramDelegate.h"
#include "StatisticsDialog.h"
#include "StatisticsSettings.h"
#include "PlotViewWidget.h"

#include <boost/version.hpp>
#include <qwt/src/qwt_global.h>

QString MainWindow::LANGUAGE_KEY = "language";

MainWindow::MainWindow() : lastCheckedAction(NULL), m_settings(qApp->organizationName(), qApp->applicationName())
{
	ui.setupUi(this);
	setAttribute(Qt::WA_DeleteOnClose);
	view = new QGraphicsView();
	setCentralWidget(view);
	scene = new Scene();
	m_document.setScene(scene);
	view->setMouseTracking(true);	//����� ���� ������������ ��� ��������� ��������� (��������� Scene::mouseMoveEvent)
	view->setRenderHints(QPainter::Antialiasing);
	view->setAlignment(Qt::AlignTop | Qt::AlignLeft);
	view->setScene(scene);
	scene->setSceneRect(0,0,2000,2000);
	connect(scene, SIGNAL(placeInsert(QPointF)), &m_document, SLOT(placeInsert(QPointF)));
	connect(scene, SIGNAL(transitionInsert(QPointF)), &m_document, SLOT(transitionInsert(QPointF)));
	connect(scene, SIGNAL(deleteItems()), this, SLOT(deleteItems()));
	connect(scene, SIGNAL(selectionChanged()), SLOT(objectsSelected()));
	connect(scene, SIGNAL(placeDoubleClick(Place*)), this, SLOT(placeDoubleClicked(Place*)));
	m_uiUpdateTimer = new QTimer(this);
	connect(m_uiUpdateTimer, SIGNAL(timeout()), this, SLOT(updateUi()));
	m_uiUpdateTimer->setInterval(500); 
	m_uiUpdateTimer->start();
	createActions();
	createToolBars();
	createDockWindows();
	createStatusBar();
	setAnimated(false);
	m_manager.setDocument(&m_document);
	connect(&m_manager, SIGNAL(stoped()), SLOT(netStoped()));
	setWindowTitle(tr("QPNet - %1").arg("untitled"));

	//����������
	m_statisticsModel = new StatisticsModel(this);
	m_statisticsModel->setAutoUpdateInterval_ms(50);
	m_statisticsModel->enableAutoUpdate(true);
	m_document.setStatisticsModel(m_statisticsModel);
	ui.treeStatistics->setModel(m_statisticsModel);
	ui.treeStatistics->expandAll();
	m_histDelegate = new HistogramDelegate(this);
	ui.treeStatistics->setItemDelegate(m_histDelegate);
	ui.treeStatistics->header()->setSectionResizeMode(QHeaderView::ResizeToContents);
	connect(scene, SIGNAL(placeContextMenu(Place*)), this, SLOT(onPlaceContextMenu(Place*)));
	connect(scene, SIGNAL(transitionContextMenu(Transition*)), this, SLOT(onTransitionContextMenu(Transition*)));

	ui.treeStatistics->setContextMenuPolicy(Qt::CustomContextMenu);
	connect(ui.treeStatistics, SIGNAL(customContextMenuRequested(const QPoint&)), this, SLOT(onStatsTreeContextMenu(const QPoint&)));

	//�������
	m_appTranslator = new QTranslator(this);
	m_qtTranslator = new QTranslator(this);
	QAction* languageToActivate = ui.englishAct;
	if(m_settings.contains(LANGUAGE_KEY))
	{//������� ���� ���������
		QString langCode = m_settings.value(LANGUAGE_KEY, ui.russianAct->icon().name()).toString();
		if(langCode == ui.russianAct->icon().name()) languageToActivate = ui.russianAct;
	}
	else
	{//���� ��������� ���, ��������� ������
		if (QLocale::system().name().left(2) == "ru") languageToActivate = ui.russianAct;
	}
	languageToActivate->trigger();
	

	//���������
	m_curStepLabel = new QLabel(this);
	statusBar()->addPermanentWidget(m_curStepLabel);

	//�� ��� �� ������� ���� ����� � �������� ���������
	if(qApp->arguments().count() > 1)
	{
		//������� ������� - ��� ������������ �����
		QString fileName = qApp->arguments().at(1);
		loadDocumentToWindow(fileName, this);
	}
}
MainWindow::~MainWindow()
{
	m_manager.stop();
	delete scene;
	delete propertyDelegate;
}
void MainWindow::deleteItems()
{
	if(scene->isEditable())m_document.deleteItems(scene->selectedItems());
}
void MainWindow::selectTool(QAction* a)
{
	if (a == ui.toolPlaceAct)
	{
		scene->setMode(Scene::insertPlace);
	}
	else if (a == ui.toolTransitionAct)
	{
		scene->setMode(Scene::insertTransition);
	}
	else if (a == ui.toolConnectionAct)
	{
		scene->setMode(Scene::connecting);	
	}
	else
	{
		scene->setMode(Scene::selectAndMove);
	}
}

void MainWindow::createActions()
{
	//file
	connect(ui.newAct, SIGNAL(triggered()), this, SLOT(newFile()));
	connect(ui.openAct, SIGNAL(triggered()), this, SLOT(open()));
	connect(ui.saveAct, SIGNAL(triggered()), this, SLOT(save()));
	connect(ui.saveAsAct, SIGNAL(triggered()), this, SLOT(saveAs()));
	connect(ui.exportAct, SIGNAL(triggered()), this, SLOT(exportToFile()));
	connect(ui.quitAct, SIGNAL(triggered()), this, SLOT(close()));
	//edit
	connect(ui.cutAct, SIGNAL(triggered()), this, SLOT(cut()));
	connect(ui.copyAct, SIGNAL(triggered()), this, SLOT(copy()));
	connect(ui.pasteAct, SIGNAL(triggered()), this, SLOT(paste()));
	connect(ui.deleteAct, SIGNAL(triggered()), this, SLOT(deleteItems()));
	connect(ui.selectAllAct, SIGNAL(triggered()), this, SLOT(selectAll()));

	ui.copyAct->setShortcuts(ui.copyAct->shortcuts() += Qt::CTRL | Qt::Key_Insert);
	ui.pasteAct->setShortcuts(ui.pasteAct->shortcuts() += Qt::SHIFT | Qt::Key_Insert);
	//languages
	QActionGroup* languageGrpup = new QActionGroup(this);
	languageGrpup->addAction(ui.russianAct);
	languageGrpup->addAction(ui.englishAct);
	ui.englishAct->setChecked(true);
	connect(languageGrpup, SIGNAL(triggered(QAction*)), SLOT(onLanguageChanged(QAction*)));
	//tools
	toolGroup = new QActionGroup(this);
	toolGroup->addAction(ui.toolPointerAct);
	toolGroup->addAction(ui.toolPlaceAct);
	toolGroup->addAction(ui.toolTransitionAct);
	toolGroup->addAction(ui.toolConnectionAct);
	ui.toolPointerAct->setChecked(true);
	connect(toolGroup, SIGNAL(triggered(QAction*)), this, SLOT(selectTool(QAction*)));
	//settings
	idleSkipGroup = new QActionGroup(this);
	idleSkipGroup->addAction(ui.idleSkipOnAct);
	idleSkipGroup->addAction(ui.idleSkipOffAct);
	ui.idleSkipOffAct->setChecked(true);
	connect(idleSkipGroup, SIGNAL(triggered(QAction*)), this, SLOT(selectIdleSkipMode(QAction*)));
	//about
	connect(ui.aboutAct, SIGNAL(triggered()), this, SLOT(about()));
	connect(ui.aboutQtAct, SIGNAL(triggered()), qApp, SLOT(aboutQt()));
}

void MainWindow::createToolBars()
{
	//��������� ��������
	scaleCombo = new QComboBox(this);
	QStringList scales;
	scales << tr("25%") << tr("50%") << tr("75%") << tr("100%") << tr("125%") << tr("150%") << tr("200%");
	scaleCombo->addItems(scales);
	scaleCombo->setCurrentIndex(3);
	connect(scaleCombo, SIGNAL(currentIndexChanged(const QString &)),
		this, SLOT(sceneScaleChanged(const QString &)));
	ui.toolsToolBar->addWidget(scaleCombo);

	//��������� �������� �����
	transModeLabel = new QLabel(this);
	transModeCombo = new QComboBox(this);
	QStringList modes;
	modes << "holding" << "non holding";
	transModeCombo->addItems(modes);
	transModeCombo->setCurrentIndex(0);
	connect(transModeCombo, SIGNAL(currentIndexChanged (int)), this, SLOT(transModeChanged(int)));
	ui.toolsToolBar->addSeparator();
	ui.toolsToolBar->addWidget(transModeLabel);
	ui.toolsToolBar->addWidget(transModeCombo);

	retranslateTransModeToolbar();
}
void MainWindow::createDockWindows()
{
	//������ ���������� ����������
	ui.viewMenu->addAction(ui.simDock->toggleViewAction());
	connect(ui.simulationWidget, SIGNAL(fastSimStart()), SLOT(runNet()));
	connect(ui.simulationWidget, SIGNAL(slowSimStart()), SLOT(slowRunNet()));
	connect(ui.simulationWidget, SIGNAL(step()), SLOT(step()));
	connect(ui.simulationWidget, SIGNAL(stopSim()), SLOT(stopNet()));
	connect(ui.simulationWidget, SIGNAL(reset()), SLOT(resetNet()));
	connect(ui.simulationWidget, SIGNAL(simSpeedChanged(int)), &m_manager, SLOT(setRunSpeed(int)));
	connect(&m_manager, SIGNAL(stoped()), ui.simulationWidget, SLOT(netStoped()));
	
	//������ ������� ��������
	ui.viewMenu->addAction(ui.propDock->toggleViewAction());
	propertyTree = new QTreeView(ui.propDock);
	propertyTree->setEditTriggers(QAbstractItemView::AllEditTriggers);
	propertyTree->setSelectionMode(QAbstractItemView::SingleSelection);
	propertyTree->setSelectionBehavior(QAbstractItemView::SelectRows);
	ui.propDock->setWidget(propertyTree);
	propertyDelegate = new PropertiesDelegate;
	propertyTree->setItemDelegate(propertyDelegate);
	treeEditTreggers = propertyTree->editTriggers();

	//������ ����������
	ui.viewMenu->addAction(ui.statisticsDock->toggleViewAction());
}
void MainWindow::createStatusBar()
{
	statusBar()->showMessage(tr("Ready"));
}
void MainWindow::closeEvent(QCloseEvent *event)
{
	if (maybeSave())
	{
		event->accept();
	}
	else
	{
		event->ignore();
	}
}
bool MainWindow::maybeSave()
{
	if (m_document.modificated())
	{
		QMessageBox::StandardButton ret;
		ret = QMessageBox::warning(this, tr("QPNet"),
			tr("The document has been modified.\n"
				"Do you want to save your changes?"),
			QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
		if (ret == QMessageBox::Save)
			return save();
		else if (ret == QMessageBox::Cancel)
			return false;
	}
	return true;
}
void MainWindow::sceneScaleChanged(const QString &scale)
{
    double newScale = scale.left(scale.indexOf(tr("%"))).toDouble() / 100.0;
    QMatrix oldMatrix = view->matrix();
    view->resetMatrix();
    view->translate(oldMatrix.dx(), oldMatrix.dy());
    view->scale(newScale, newScale);
}
void MainWindow::newFile()
{
	MainWindow* nw = new MainWindow;
	nw->show();
}
void MainWindow::open()
{
	QString fileName = QFileDialog::getOpenFileName(this, QString(), QString(), tr("QPNet (*.xqp)"));
	if (!fileName.isEmpty())
	{
		if (m_document.is_untitled && !m_document.modificated())
		{
			loadDocumentToWindow(fileName, this);

		}
		else
		{
			MainWindow* nw = new MainWindow;
			loadDocumentToWindow(fileName, nw);
			nw->show();
		}
	}
}
bool MainWindow::save()
{
	if (m_document.is_untitled)
		return saveAs();
	else
		return m_document.save(m_document.cur_file);
}
bool MainWindow::saveAs()
{
	QFileDialog dialog(this, tr("Save As..."), m_document.cur_file, tr("QPNet (*.xqp)"));
	dialog.setDefaultSuffix("xqp");
	dialog.setAcceptMode(QFileDialog::AcceptSave);
	dialog.setFileMode(QFileDialog::AnyFile);
	if (dialog.exec())
	{
		QString fileName = dialog.selectedFiles()[0];
		if (fileName.isEmpty())
			return false;
		setWindowTitle(tr("QPNet - %1").arg(fileName));
		return m_document.save(fileName);
	}
	else
		return false;
}
void MainWindow::stopNet()
{
	m_manager.stop();
	enableEdit();
	m_statisticsModel->updateViews();
}
void MainWindow::runNet()
{
	qStableSort(m_document.transitions.begin(),m_document.transitions.end(),TransitionLessThan); ///< @todo move to Document
	disableEdit();

	m_manager.run();
}
void MainWindow::step()
{
	qStableSort(m_document.transitions.begin(),m_document.transitions.end(),TransitionLessThan);
	m_manager.step();
	updateUi();
}
void MainWindow::resetNet()
{
	m_document.reset();
	m_statisticsModel->reset();
	m_manager.reset();
	ui.treeStatistics->expandAll();
}
void MainWindow::slowRunNet()
{
	disableEdit();
	qStableSort(m_document.transitions.begin(),m_document.transitions.end(),TransitionLessThan);
	m_manager.slowRun();
}
void MainWindow::readSettings()
{}
void MainWindow::writeSettings()
{}
QString MainWindow::strippedName(const QString &fullFileName)
{
	return fullFileName;
}

void MainWindow::objectsSelected()
{
	QList<QGraphicsItem *> objects = scene->selectedItems();
	delete propertyTree->model();
	if (objects.count() == 1)
	{
		if(QObject* o = dynamic_cast<QObject*>(objects[0]))
		{
			propertyTree->setModel(new PropertiesModel(o));
			propertyTree->expandAll();
		}
	}
	bool a = objects.count();
	ui.cutAct->setEnabled(a);
	ui.copyAct->setEnabled(a);
	ui.deleteAct->setEnabled(a);
}
void MainWindow::updateUi()
{
	static qint64 lastStep = 0;
	static QElapsedTimer elapsed;
	//�������� ��� ������� �����, ����� ��� ����������� ��� ����� ����� ������ ���� � �����
	qint64 curStep = m_manager.currentStep();
	qint64 timePassed = elapsed.restart();
	
	qreal stepsPassed = curStep - lastStep;
	lastStep = curStep;
	if(stepsPassed < 0) stepsPassed = 0.0;
	ui.simulationWidget->updateSPMS(stepsPassed / timePassed );

	QString str( QLocale::system().toString(curStep) );
	str.prepend(tr("Current step: "));
	m_curStepLabel->setText(str);
}
void MainWindow::about()
{
	static const QString p = QString::fromLatin1("<p>");
	static const QString cp = QString::fromLatin1("</p>");
	QString aboutText;

	aboutText = p + qApp->applicationName() + tr(" ver. ") + qApp->applicationVersion() + cp;
	aboutText += p + tr("Synchronous Petri Nets' emulator") + cp;
	aboutText += p + tr("Created by students of <a href='https://www.mirea.ru/'>MIREA</a>, Moscow") + cp;
	aboutText += p + tr("Project hosting: <a href = 'https://sourceforge.net/projects/qpnet/'>https://sourceforge.net/projects/qpnet/") + cp;
	aboutText += p + tr("Utilized libraries: <a href='http://qt-project.org/'>Qt</a> ver. ")+ QString::fromLatin1(qVersion()) + 
									   tr(", <a href='http://www.boost.org/'>Boost</a> ver. ") + QString::fromLatin1(BOOST_LIB_VERSION) + 
									   tr(", <a href='http://qwt.sourceforge.net/'>Qwt</a> ver. ") + QString::fromLatin1(QWT_VERSION_STR) + cp;

	QMessageBox::about(this, tr("About QPNet"), aboutText);
}
void MainWindow::selectAll()
{
	foreach(QGraphicsItem* item, scene->items())
	{
		item->setSelected(true);
	}
}
void MainWindow::paste()
{
	scene->clearSelection();
	QDomDocument doc;
	doc.setContent(qApp->clipboard()->text());
	QDomElement el = doc.documentElement();
	QPoint p = view->mapFromGlobal(QCursor::pos());
	m_document.append(&el, true, p);
}
void MainWindow::copy()
{
	qApp->clipboard()->setText(m_document.getXML(scene->selectedItems()));
}
void MainWindow::cut()
{
	copy();
	deleteItems();
}
void MainWindow::exportToFile()
{
	QString filter;
	bool b = true;
	foreach (QByteArray format, QImageWriter::supportedImageFormats())
	{
		if (b)
			b = false;
		else
			filter += ";;";
		filter += tr("%1 (*.%2)").arg(QString(format).toUpper()).arg(QString(format));
	}
	QString fileName = QFileDialog::getSaveFileName(this, tr("Export"), QString(), filter);
	if (fileName.isEmpty())
		return;
	QImage img(scene->sceneRect().size().toSize(),QImage::Format_RGB32);
	QPainter p(&img);
	p.fillRect(scene->sceneRect(),Qt::white);
	scene->render(&p);
	img.save(fileName);
}
void MainWindow::disableEdit()
{
	scene->setEditable(false);
	ui.pasteAct->setEnabled(false);
	ui.selectAllAct->setEnabled(false);
	transModeCombo->setEnabled(false);

	//�������� ����� ������ �������������� ������ ������� � �������� ��������������
	treeEditTreggers = propertyTree->editTriggers();
	propertyTree->setEditTriggers(QAbstractItemView::NoEditTriggers);

	//�������� ���������� ������ ����������, ������� ���������, ����������� ��� ���������
	lastCheckedAction = toolGroup->checkedAction();
	ui.toolPointerAct->trigger();
	ui.toolPlaceAct->setEnabled(false);
	ui.toolTransitionAct->setEnabled(false);
	ui.toolConnectionAct->setEnabled(false);

	//������� ��������� ������������
	idleSkipGroup->setEnabled(false);
}
void MainWindow::enableEdit()
{
	scene->setEditable(true);
	ui.pasteAct->setEnabled(true);
	ui.selectAllAct->setEnabled(true);
	transModeCombo->setEnabled(true);

	//����������� ����� ������ ��������������
	propertyTree->setEditTriggers(treeEditTreggers);

	//������������ ��� �����������, ������� ��������� ��������������
	ui.toolPlaceAct->setEnabled(true);
	ui.toolTransitionAct->setEnabled(true);
	ui.toolConnectionAct->setEnabled(true);
	if(lastCheckedAction)lastCheckedAction->trigger();

	//������� ��������� ����������
	idleSkipGroup->setEnabled(true);
}
void MainWindow::netStoped()
{
	QMessageBox::critical(0,tr("Simulation"),tr("No transition for execute"));
	enableEdit();
}

void MainWindow::transModeChanged(int index)
{
	bool nonHolding = (index == 0) ? false : true;
	m_document.setTransitionsNonHolding(nonHolding);
	m_document.reset();
}

void MainWindow::loadDocumentToWindow(QString fileName, MainWindow* w)
{
	w->m_document.load(fileName);
	w->m_document.areTransitionsNonHolding() ? w->transModeCombo->setCurrentIndex(1) : w->transModeCombo->setCurrentIndex(0);
	w->setWindowTitle(tr("QPNet - %1").arg(fileName));
}

void MainWindow::selectIdleSkipMode(QAction* a)
{
	m_manager.setIdleSkip(a == ui.idleSkipOnAct);
}

void MainWindow::placeDoubleClicked(Place* p)
{
	m_statisticsModel->addPlace(p);
}

void MainWindow::onPlaceContextMenu(Place* p)
{
	QMenu m(this);
	QAction* collectStats = m.addAction(tr("Collect statistics..."));
	QAction* collectStatsDefault = m.addAction(tr("Collect quick statistics"));
	if(QAction* a = m.exec(QCursor::pos()))
	{
		if(a == collectStatsDefault)
		{
			m_statisticsModel->addPlace(p);
			m_statisticsModel->setSettings(p, StatisticsSettings::quickPlaceSettings());
		}
		else if(a == collectStats)
		{
			PlaceStatisticsDialog dlg(p->getName(), this);
			dlg.setSettings(StatisticsSettings::quickPlaceSettings());
			if(QDialog::Accepted == dlg.exec())
			{
				//�������� ������
				m_statisticsModel->addPlace(p);
				m_statisticsModel->setSettings(p, dlg.settings());
			}
		}
	}
}

void MainWindow::onTransitionContextMenu(Transition* t)
{
	QMenu m(this);
	QAction* collectStats = m.addAction(tr("Collect statistics..."));
	QAction* collectStatsDefault = m.addAction(tr("Collect quick statistics"));
	if(QAction* a = m.exec(QCursor::pos()))
	{
		if(a == collectStatsDefault)
		{
			m_statisticsModel->addTransition(t);
			m_statisticsModel->setSettings(t, StatisticsSettings::quickTransitionSettings());
		}
		else if(a == collectStats)
		{
			TransitionStatisticsDialog dlg(t->getName(), this);
			dlg.setSettings(StatisticsSettings::quickTransitionSettings());
			if(QDialog::Accepted == dlg.exec())
			{
				//�������� ������
				m_statisticsModel->addTransition(t);
				m_statisticsModel->setSettings(t, dlg.settings());
			}
		}
	}
}

void MainWindow::onStatsTreeContextMenu(const QPoint& pos)
{
	QModelIndex idx = ui.treeStatistics->indexAt(pos);
	if(idx.isValid())
	{
		const Object* o = idx.data(StatisticsModel::ObjectBasePtrRole).value<const Object*>();
		switch(idx.data(StatisticsModel::ObjectTypeRole).toInt())
		{
		case StatisticsModel::RecordForPlace:
			doStatisticsContextMenu(o, true);
			break;
		case StatisticsModel::RecordForTransition:
			doStatisticsContextMenu(o, false);
			break;
		}
	}
}

void MainWindow::onStatisticsContextMenu(const Place* p)
{
	doStatisticsContextMenu(p, true);
}

void MainWindow::onStatisticsContextMenu(const Transition* t)
{
	doStatisticsContextMenu(t, false);
}

void MainWindow::doStatisticsContextMenu(const Object* o, bool isPlace)
{
	StatisticsSettings settings = m_statisticsModel->settings(o);

	if(o != NULL && settings.isValid())
	{
		//������� ����������� ����
		QMenu m(this);
		QAction* changeStatSettings = m.addAction(tr("Change settings"));
		QAction* remove = m.addAction(tr("Remove"));
		QAction* reset = m.addAction(tr("Reset"));
		m.addSeparator();
		QAction* showFull = m.addAction(tr("Show full"));
		if(QAction* a = m.exec(QCursor::pos()))
		{
			if(a == changeStatSettings)
			{
				StatisticsDialog* dlg;
				if(isPlace)dlg = new PlaceStatisticsDialog(o->getName(), this);
				else dlg = new TransitionStatisticsDialog(o->getName(), this);
				dlg->setSettings(settings);
				if(QDialog::Accepted == dlg->exec())
				{
					//�������� ������
					m_statisticsModel->setSettings(o, dlg->settings());
				}
				delete dlg;
			}
			else if(a == remove)
			{
				m_statisticsModel->removeObject(o);
			}
			else if(a == reset)
			{
				m_statisticsModel->resetStatistics(o);
			}
			else if(a == showFull)
			{
				PlotViewWidget* pvw = new PlotViewWidget(this, Qt::Window);//������ - ����
				pvw->setAttribute(Qt::WA_DeleteOnClose);
				connect(pvw, SIGNAL(listContextMenu(const Place*)), SLOT(onStatisticsContextMenu(const Place*)));
				connect(pvw, SIGNAL(listContextMenu(const Transition*)), SLOT(onStatisticsContextMenu(const Transition*)));
				pvw->setModel(m_statisticsModel);
				if(isPlace)pvw->setPlotMode(PlotViewWidget::PlotPlaceDensity);
				else pvw->setPlotMode(PlotViewWidget::PlotTransIntervalDensity);
				pvw->show();
			}
		}
	}
}

void MainWindow::onLanguageChanged(QAction* act)
{
	qApp->removeTranslator(m_appTranslator);
	qApp->removeTranslator(m_qtTranslator);
	if(act == ui.russianAct)
	{
		m_appTranslator->load(":/qpnet_ru");
		m_qtTranslator->load(":/qt_ru");

		qApp->installTranslator(m_appTranslator);
		qApp->installTranslator(m_qtTranslator);
	}
	ui.retranslateUi(this);
	retranslateTransModeToolbar();
	m_settings.setValue(LANGUAGE_KEY, act->icon().name());
}

void MainWindow::retranslateTransModeToolbar()
{
	transModeLabel->setText(tr("Transition mode: "));
	transModeCombo->setItemText(0, tr("holding"));
	transModeCombo->setItemText(1, tr("non holding"));
}
