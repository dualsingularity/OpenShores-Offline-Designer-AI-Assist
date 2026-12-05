// AI assistance: its entries in the designer's menus.
#include "auaimenu.h"
//
#include "auaiexportcommand.h"
#include "auaihelp.h"
#include "auaiimportcommand.h"
#include "audesignerview.h"
#include <QAction>
#include <QMenu>

void AuAiMenu::Add(QMenu* fileMenu, AuDesignerView* view)
{
	QAction* exportAi = fileMenu->addAction(QIcon(":data/ScMesh.png"),
			QObject::tr("Export for A&I..."));
	QObject::connect(exportAi, &QAction::triggered, view, [view]() { AuAiExport::RunCommand(view); });
	QAction* importAi = fileMenu->addAction(QIcon(":data/ScMesh.png"),
			QObject::tr("I&mport AI Changes..."));
	QObject::connect(importAi, &QAction::triggered, view, [view]() { AuAiExport::RunImportCommand(view); });
}

void AuAiMenu::AddHelp(QMenu* helpMenu, QWidget* parent)
{
	QAction* help = helpMenu->addAction(QIcon(":data/ScMesh.png"), QObject::tr("Using the A&I Helper..."));
	QObject::connect(help, &QAction::triggered, parent, [parent]() { AuAiHelp::Show(parent); });
}
