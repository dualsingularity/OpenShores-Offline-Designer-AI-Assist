// AI assistance: the "Export for AI" designer command.
#include "auaiexportcommand.h"
//
#include "auaiexport.h"
#include "audesignerview.h"
#include "auscdesign.h"
#include "dadesigner.h"
#include "daperson.h"
#include <QApplication>
#include <QFile>
#include <QFileDialog>
#include <QMessageBox>

void AuAiExport::RunCommand(AuDesignerView* view)
{
	if(!view)
		return;
	const QString title = QObject::tr("Export for AI");
	const QString fileName = QFileDialog::getSaveFileName(view, title, "design.json",
			QObject::tr("JSON Files (*.json);;All Files (*.*)"));
	if(fileName.isEmpty())
		return;

	AuScDesign* copy = 0;
	AuId viewerId;
	DaPerson* person;
	view->LockSceneAtom(&person);
	if(person)
	{
		DaDesigner* designer = person->FindParentDesignerInEnv();
		if(designer)
		{
			const AuScDesign* design = dynamic_cast<const AuScDesign*>(designer->LockDesignForRead());
			if(design)
			{
				copy = new AuScDesign(*design);
				viewerId = person->Id();
			}
			designer->UnlockDesign();
		}
	}
	view->UnlockSceneAtom();

	QByteArray json;
	if(copy)
	{
		// The designer drops figures such as hull volume when parts change, until Refresh Obstructions. Work them out
		// on the copy, so the export is right and the open design is left alone. Outside the locks, as it can be slow.
		QApplication::setOverrideCursor(Qt::WaitCursor);
		copy->RefreshObstructionsCache();
		json = ToJson(*copy, viewerId);
		QApplication::restoreOverrideCursor();
		delete copy;
	}

	if(json.isEmpty())
	{
		QMessageBox::warning(view, title, QObject::tr("Open a spacecraft design first."));
		return;
	}

	QFile file(fileName);
	if(!file.open(QIODevice::WriteOnly) || file.write(json) != json.size())
		QMessageBox::warning(view, title, QObject::tr("The file could not be written."));
}
