// AI assistance: how to use it, and a copy of the kit to give the assistant.
#include "auaihelp.h"
//
#include "audialog.h"
#include "auapp.h"
#include <QDesktopServices>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QMessageBox>
#include <QPushButton>
#include <QTextBrowser>
#include <QUrl>
#include <QVBoxLayout>

// The kit is compiled into this library, which is static, so its resources must be asked for by name.
static void InitKitResources()
{
	Q_INIT_RESOURCE(auaikit);
}

namespace
{
	const char* const c_KitFiles[] = { "START-HERE.md", "1-instructions.md", "2-reference.md", "3-examples.md" };

	void SaveKit(QWidget* parent)
	{
		static QString lastFolder;
		const QString title = QObject::tr("Save AI Kit");
		const QString folder = QFileDialog::getExistingDirectory(parent, QObject::tr("Choose a folder for the AI kit"),
				lastFolder.isEmpty() ? QDir::homePath() : lastFolder);
		if(folder.isEmpty())
			return;
		lastFolder = folder;
		const QDir dir(folder);

		QStringList present;
		for(const char* name : c_KitFiles)
			if(dir.exists(name))
				present << name;
		if(!present.isEmpty() && QMessageBox::question(parent, title,
				QObject::tr("These files are already in that folder:\n\n%1\n\nReplace them?").arg(present.join("\n")),
				QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)
			return;

		InitKitResources();
		for(const char* name : c_KitFiles)
		{
			QFile from(QString(":/ai-kit/") + name);
			QFile to(dir.filePath(name));
			QByteArray data;
			if(from.open(QIODevice::ReadOnly))
				data = from.readAll();
			if(data.isEmpty() || !to.open(QIODevice::WriteOnly) || to.write(data) != data.size() || !to.flush())
			{
				QMessageBox::warning(parent, title,
						QObject::tr("%1 could not be written. Try another folder.").arg(name));
				return;
			}
		}
		QDesktopServices::openUrl(QUrl::fromLocalFile(dir.absolutePath()));
	}
}

void AuAiHelp::Show(QWidget* parent)
{
	AuDialog dlg(parent);
	dlg.setAuDlgTitle(QObject::tr("Using the AI Helper"));
	dlg.setAuDlgIcon(QIcon(auApp->Icon32()));

	QTextBrowser* browser = new QTextBrowser(&dlg);
	browser->setReadOnly(true);
	browser->setHtml(QObject::tr("<html>"
			"<h3>Design ships with an AI assistant</h3>"
			"<ol>"
			"<li>Click <b>Save AI Kit...</b> and choose a folder.</li>"
			"<li>Start a new chat with an assistant that accepts uploads. Attach <b>1-instructions.md</b>, "
			"<b>2-reference.md</b> and <b>3-examples.md</b>.</li>"
			"<li>For a new ship, describe what you want. To change an existing one, open it, use "
			"<b>File &rarr; Export for AI...</b> and attach that file too.</li>"
			"<li>Download the JSON file the assistant provides. Or, if it only shows the text, paste all of it into a "
			"plain text editor and save it with a name ending in <b>.json</b>.</li>"
			"<li>Use <b>File &rarr; Import AI Changes...</b> and pick that file. For a new ship, start from an empty "
			"New Spacecraft.</li>"
			"<li>Check the design report, then tell the assistant what to change. Screenshots help.</li>"
			"</ol>"
			"<p><b>If an import is refused,</b> nothing changes. Copy the message back to the assistant.</p>"
			"<p><b>To reverse an import,</b> use Undo. It does not restore system volumes or the texture palette.</p>"
			"<p><b>Before sharing an export,</b> remember that it includes your custom textures.</p>"
			"</html>"));

	QDialogButtonBox* buttons = new QDialogButtonBox(QDialogButtonBox::Close, &dlg);
	QPushButton* save = buttons->addButton(QObject::tr("Save AI Kit..."), QDialogButtonBox::ActionRole);
	QObject::connect(save, &QPushButton::clicked, &dlg, [&dlg]() { SaveKit(&dlg); });
	QObject::connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);

	QVBoxLayout* lay = new QVBoxLayout;
	lay->addWidget(browser);
	lay->addWidget(buttons);
	lay->setMargin(2);
	lay->setSpacing(2);
	browser->setMinimumSize(560, 440);
	dlg.setAuDlgLayout(lay);
	dlg.exec();
}
