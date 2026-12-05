// AI assistance: its entries in the designer's File menu.
#ifndef AUAIMENU_H
#define AUAIMENU_H

class AuDesignerView;
class QMenu;
class QWidget;

namespace AuAiMenu
{
	void Add(QMenu* fileMenu, AuDesignerView* view);
	void AddHelp(QMenu* helpMenu, QWidget* parent);
}

#endif
