#include "departmentview.h"
#include "ui_departmentview.h"
#include "idatabase.h"

#include <QHeaderView>
#include <QMessageBox>

DepartmentView::DepartmentView(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::DepartmentView)
{
    ui->setupUi(this);

    ui->tableView->setSelectionBehavior(QAbstractItemView::SelectRows);       // 点击选中整行
    ui->tableView->setSelectionMode(QAbstractItemView::SingleSelection);      // 只能单选一行
    ui->tableView->setEditTriggers(QAbstractItemView::NoEditTriggers);        // 表格内不允许直接编辑
    ui->tableView->setAlternatingRowColors(true);                             // 隔行变色
    ui->tableView->verticalHeader()->setVisible(false);                       // 隐藏行号列
    ui->tableView->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch); // 列宽自适应，避免表头被裁

    IDatabase &iDatabase = IDatabase::getInstance();
    if (iDatabase.initDepartmentModel()) {
        ui->tableView->setModel(iDatabase.departmentTabModel);
        ui->tableView->setSelectionModel(iDatabase.theDepartmentSelection);
    } else {
        QMessageBox::critical(this, "错误", "科室数据加载失败：" +
                              IDatabase::getInstance().departmentTabModel->lastError().text());
    }
}

DepartmentView::~DepartmentView()
{
    delete ui;
}

void DepartmentView::on_btAdd_clicked()
{
    int curRow = IDatabase::getInstance().addNewDepartment();
    if (curRow < 0) {
        QMessageBox::warning(this, "提示", "新增记录失败，请检查数据库连接");
        return;
    }
    emit goDepartmentEditView(curRow);
}

void DepartmentView::on_btSearch_clicked()
{
    QString key = ui->txtSearch->text().trimmed();
    QString filter;
    if (!key.isEmpty()) {
        QString safe = key;
        safe.replace("'", "''");     // 单引号转义，避免拼 SQL 出错
        filter = QString("NAME like '%%1%' or ID like '%%1%'").arg(safe);
    }
    if (!IDatabase::getInstance().searchDepartment(filter))
        QMessageBox::warning(this, "提示", "查询失败：" +
                             IDatabase::getInstance().departmentTabModel->lastError().text());
}

void DepartmentView::on_btDelete_clicked()
{
    QSqlTableModel *model = IDatabase::getInstance().departmentTabModel;
    QModelIndex curIndex = IDatabase::getInstance().theDepartmentSelection->currentIndex();
    if (!curIndex.isValid()) {
        QMessageBox::information(this, "提示", "请先在列表中选择要删除的科室");
        return;
    }

    QString deptId   = model->data(model->index(curIndex.row(), 0)).toString();
    QString deptName = model->data(model->index(curIndex.row(), 1)).toString();

    // Department.ID 是 Doctor.DEPARTMENT_ID 的外键，SQLite 默认不强制约束，
    // 所以这里主动拦一下，避免删完科室后医生的科室变成空白
    int doctorCount = IDatabase::getInstance().doctorCountInDepartment(deptId);
    if (doctorCount > 0) {
        QMessageBox::warning(this, "无法删除",
                             QString("科室「%1」下还有 %2 位医生，请先修改或删除这些医生的科室。")
                             .arg(deptName).arg(doctorCount));
        return;
    }
    if (doctorCount < 0) {
        QMessageBox::warning(this, "提示", "检查科室引用情况失败，请稍后重试");
        return;
    }

    if (QMessageBox::question(this, "确认删除",
                              QString("确定要删除科室「%1」吗？该操作不可撤销。").arg(deptName),
                              QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)
        return;

    if (IDatabase::getInstance().deleteCurrentDepartment())
        QMessageBox::information(this, "完成", "删除成功");
    else
        QMessageBox::critical(this, "删除失败", "删除失败：" +
                              IDatabase::getInstance().departmentTabModel->lastError().text());
}

void DepartmentView::on_btEdit_clicked()
{
    QModelIndex curIndex = IDatabase::getInstance().theDepartmentSelection->currentIndex();
    if (!curIndex.isValid()) {
        QMessageBox::information(this, "提示", "请先在列表中选择要修改的科室");
        return;
    }
    emit goDepartmentEditView(curIndex.row());
}
