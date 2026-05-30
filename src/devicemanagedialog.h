#pragma once
#include <QDialog>
#include <QListWidget>
#include <QLineEdit>
#include <QSpinBox>
#include <QPushButton>
#include <QLabel>
#include <QHBoxLayout>
#include <QVBoxLayout>

#include "devicemanager.h"

// 设备管理对话框：增删改 + 上下移动
class DeviceManageDialog : public QDialog
{
    Q_OBJECT
public:
    explicit DeviceManageDialog(DeviceManager *manager, QWidget *parent = nullptr);

private slots:
    void onAddDevice();
    void onEditDevice();
    void onDeleteDevice();
    void onMoveUp();
    void onMoveDown();
    void onSelectionChanged();

private:
    void refreshList();
    int selectedDeviceIndex();

    DeviceManager *m_manager;

    QListWidget  *m_listWidget;

    QLineEdit    *m_nameEdit;
    QLineEdit    *m_ipEdit;
    QSpinBox     *m_portSpin;

    QPushButton  *m_addBtn;
    QPushButton  *m_editBtn;
    QPushButton  *m_deleteBtn;
    QPushButton  *m_upBtn;
    QPushButton  *m_downBtn;
};
