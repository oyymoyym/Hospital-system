#include "idatabase.h"
#include <QUuid>

void IDatabase::ininDatabase()
{
    database=QSqlDatabase::addDatabase("QSQLITE");
    QString aFile="D:/azuoye/qt/lab3/code/lab3.db";
    database.setDatabaseName(aFile);

    if(!database.open()){
        qDebug()<< "failed to open database";
    }else
        qDebug()<< "open database is ok";
}

bool IDatabase::initPatientModel()
{
    patientTabModel=new QSqlTableModel(this,database);
    patientTabModel->setTable("patient");
    patientTabModel->setEditStrategy(QSqlTableModel::OnManualSubmit); //数据保存方式
    patientTabModel->setSort(patientTabModel->fieldIndex("name"),Qt::AscendingOrder);
    if(!(patientTabModel)->select())
        return false;
    thePatientSelection=new QItemSelectionModel(patientTabModel);
    return true;
}

int IDatabase::addNewPatient()
{
    int row = patientTabModel->rowCount();
    patientTabModel->insertRow(row, QModelIndex());
    patientTabModel->setData(patientTabModel->index(row, 0),
                             QUuid::createUuid().toString(QUuid::WithoutBraces));
    patientTabModel->setData(patientTabModel->index(row, patientTabModel->fieldIndex("CREATEDTIMESTAMP")),
                             QDateTime::currentDateTime().toString("yyyy-MM-dd"));
    return row;
}


bool IDatabase::searchPatient(QString filter)
{
    patientTabModel->setFilter(filter);
    return patientTabModel->select();
}

bool IDatabase::deleteCurrentPatient()
{
    QModelIndex curIndex = thePatientSelection->currentIndex();
    if (!curIndex.isValid())
        return false;

    patientTabModel->removeRow(curIndex.row());
    if (!patientTabModel->submitAll()) {
        qDebug() << "delete patient failed:" << patientTabModel->lastError().text();
        patientTabModel->revertAll();      // 失败要回滚，别把模型留在待提交状态
        return false;
    }
    patientTabModel->select();
    return true;
}

bool IDatabase::submitPatientEdit()
{
    return patientTabModel->submitAll();
}

void IDatabase::revertPatientEdit()
{
    patientTabModel->revert();
}

// ==================== 医生管理 ====================

bool IDatabase::initDoctorModel()
{
    if (!doctorTabModel) {
        doctorTabModel = new QSqlRelationalTableModel(this, database);
        doctorTabModel->setTable("Doctor");
        doctorTabModel->setEditStrategy(QSqlTableModel::OnManualSubmit); // 手动提交，点“保存”才写库

        // 外键：第 3 列 DEPARTMENT_ID -> Department.ID，显示 Department.NAME
        doctorTabModel->setRelation(DOCTOR_DEPT_COLUMN, QSqlRelation("Department", "ID", "NAME"));
        doctorTabModel->setSort(doctorTabModel->fieldIndex("NAME"), Qt::AscendingOrder);

        doctorTabModel->setHeaderData(0, Qt::Horizontal, "ID");
        doctorTabModel->setHeaderData(1, Qt::Horizontal, "工号");
        doctorTabModel->setHeaderData(2, Qt::Horizontal, "姓名");
        doctorTabModel->setHeaderData(DOCTOR_DEPT_COLUMN, Qt::Horizontal, "科室");
    } else {
        // 复用已建好的模型时清掉上次的查询条件，避免再次进入页面只看到过滤后的结果
        doctorTabModel->setFilter(QString());
    }

    if (!doctorTabModel->select()) {
        qDebug() << "doctor select failed:" << doctorTabModel->lastError().text();
        return false;
    }

    if (!theDoctorSelection)
        theDoctorSelection = new QItemSelectionModel(doctorTabModel);
    else
        theDoctorSelection->setModel(doctorTabModel);

    return true;
}

int IDatabase::addNewDoctor()
{
    if (!doctorTabModel)
        return -1;

    int row = doctorTabModel->rowCount();
    if (!doctorTabModel->insertRow(row)) {
        qDebug() << "insert doctor row failed:" << doctorTabModel->lastError().text();
        return -1;
    }

    // Doctor.ID 是 NOT NULL 主键，必须给值，否则 submitAll 会因约束失败
    QString newId = QUuid::createUuid().toString().remove('{').remove('}');
    doctorTabModel->setData(doctorTabModel->index(row, 0), newId);
    return row;
}

bool IDatabase::searchDoctor(QString filter)
{
    if (!doctorTabModel)
        return false;

    doctorTabModel->setFilter(filter);
    bool ok = doctorTabModel->select();
    if (!ok)
        qDebug() << "doctor search failed:" << doctorTabModel->lastError().text();
    return ok;
}

bool IDatabase::deleteCurrentDoctor()
{
    if (!doctorTabModel || !theDoctorSelection)
        return false;

    QModelIndex curIndex = theDoctorSelection->currentIndex();
    if (!curIndex.isValid())
        return false;

    doctorTabModel->removeRow(curIndex.row());
    if (!doctorTabModel->submitAll()) {
        qDebug() << "delete doctor failed:" << doctorTabModel->lastError().text();
        doctorTabModel->revertAll();   // 删除失败要回滚，避免模型停在待提交状态
        return false;
    }
    doctorTabModel->select();
    return true;
}

bool IDatabase::submitDoctorEdit()
{
    if (!doctorTabModel)
        return false;

    if (!doctorTabModel->submitAll()) {
        qDebug() << "submit doctor failed:" << doctorTabModel->lastError().text();
        return false;
    }
    doctorTabModel->select();          // 提交成功后重新查询，保证列表与库一致
    return true;
}

void IDatabase::revertDoctorEdit()
{
    if (!doctorTabModel)
        return;

    doctorTabModel->revertAll();       // 连“新增的待提交行”一起撤销
    doctorTabModel->select();
}

QList<QPair<QString, QString> > IDatabase::allDepartments()
{
    QList<QPair<QString, QString> > list;
    QSqlQuery query(database);
    if (query.exec("select ID, NAME from Department order by NAME")) {
        while (query.next())
            list.append(qMakePair(query.value(0).toString(), query.value(1).toString()));
    } else {
        qDebug() << "query department failed:" << query.lastError().text();
    }
    return list;
}

// ==================== 科室管理 ====================

QString IDatabase::nextDepartmentId()
{
    QSqlQuery query(database);
    for (int i = 1; i < 10000; ++i) {
        QString id = QString("D%1").arg(i, 3, 10, QChar('0'));   // D001、D002……
        query.prepare("select count(*) from Department where ID = ?");
        query.addBindValue(id);
        if (query.exec() && query.next() && query.value(0).toInt() == 0)
            return id;
    }
    // 极端情况兜底：编号用尽时退回 UUID
    return QUuid::createUuid().toString(QUuid::WithoutBraces);
}

void IDatabase::refreshDoctorRelation()
{
    if (!doctorTabModel)
        return;

    // 关系表（Department）是单独一份缓存，科室改名/新增后必须重查一次，
    // 否则医生列表里还是旧的科室名称
    if (QSqlTableModel *rel = doctorTabModel->relationModel(DOCTOR_DEPT_COLUMN))
        rel->select();
    doctorTabModel->select();
}

bool IDatabase::initDepartmentModel()
{
    if (!departmentTabModel) {
        departmentTabModel = new QSqlTableModel(this, database);
        departmentTabModel->setTable("Department");
        departmentTabModel->setEditStrategy(QSqlTableModel::OnManualSubmit); // 手动提交，点“保存”才写库
        departmentTabModel->setSort(departmentTabModel->fieldIndex("ID"), Qt::AscendingOrder);

        // 表头中文化：列号对应 Department 表的 ID、NAME
        departmentTabModel->setHeaderData(0, Qt::Horizontal, "编号");
        departmentTabModel->setHeaderData(1, Qt::Horizontal, "科室名称");
    } else {
        // 复用模型时清掉上次的查询条件
        departmentTabModel->setFilter(QString());
    }

    if (!departmentTabModel->select()) {
        qDebug() << "department select failed:" << departmentTabModel->lastError().text();
        return false;
    }

    if (!theDepartmentSelection)
        theDepartmentSelection = new QItemSelectionModel(departmentTabModel);
    else
        theDepartmentSelection->setModel(departmentTabModel);

    return true;
}

int IDatabase::addNewDepartment()
{
    if (!departmentTabModel)
        return -1;

    int row = departmentTabModel->rowCount();
    if (!departmentTabModel->insertRow(row)) {
        qDebug() << "insert department row failed:" << departmentTabModel->lastError().text();
        return -1;
    }

    // Department.ID 是 NOT NULL 主键，必须给值，否则 submitAll 会因约束失败
    departmentTabModel->setData(departmentTabModel->index(row, 0), nextDepartmentId());
    return row;
}

bool IDatabase::searchDepartment(QString filter)
{
    if (!departmentTabModel)
        return false;

    departmentTabModel->setFilter(filter);
    bool ok = departmentTabModel->select();
    if (!ok)
        qDebug() << "department search failed:" << departmentTabModel->lastError().text();
    return ok;
}

bool IDatabase::deleteCurrentDepartment()
{
    if (!departmentTabModel || !theDepartmentSelection)
        return false;

    QModelIndex curIndex = theDepartmentSelection->currentIndex();
    if (!curIndex.isValid())
        return false;

    departmentTabModel->removeRow(curIndex.row());
    if (!departmentTabModel->submitAll()) {
        qDebug() << "delete department failed:" << departmentTabModel->lastError().text();
        departmentTabModel->revertAll();   // 删除失败要回滚，避免模型停在待提交状态
        return false;
    }
    departmentTabModel->select();
    refreshDoctorRelation();               // 科室少了，医生列表的显示要跟着刷新
    return true;
}

bool IDatabase::submitDepartmentEdit()
{
    if (!departmentTabModel)
        return false;

    if (!departmentTabModel->submitAll()) {
        qDebug() << "submit department failed:" << departmentTabModel->lastError().text();
        return false;
    }
    departmentTabModel->select();          // 提交成功后重新查询，保证列表与库一致
    refreshDoctorRelation();               // 新科室要出现在医生的科室下拉框里
    return true;
}

void IDatabase::revertDepartmentEdit()
{
    if (!departmentTabModel)
        return;

    departmentTabModel->revertAll();       // 连“新增的待提交行”一起撤销
    departmentTabModel->select();
}

int IDatabase::doctorCountInDepartment(const QString &deptId)
{
    QSqlQuery query(database);
    query.prepare("select count(*) from Doctor where DEPARTMENT_ID = ?");
    query.addBindValue(deptId);
    if (query.exec() && query.next())
        return query.value(0).toInt();
    qDebug() << "count doctor failed:" << query.lastError().text();
    return -1;
}

bool IDatabase::departmentNameExists(const QString &name, const QString &exceptId)
{
    QSqlQuery query(database);
    if (exceptId.isEmpty()) {
        // 新增：全表查重。注意不能写成 ID <> ?，空 QString 会绑成 NULL，
        // 而 ID <> NULL 恒为未知，结果永远是 0 条
        query.prepare("select count(*) from Department where NAME = ?");
        query.addBindValue(name);
    } else {
        query.prepare("select count(*) from Department where NAME = ? and ID <> ?");
        query.addBindValue(name);
        query.addBindValue(exceptId);
    }
    if (query.exec() && query.next())
        return query.value(0).toInt() > 0;
    qDebug() << "check department name failed:" << query.lastError().text();
    return false;
}

QString IDatabase::userLogin(QString userName, QString password)
{
    QSqlQuery query; //查询出当前记录的所有字段
    query.prepare("select username,password from user where username = :USER");
    query.bindValue(":USER", userName);
    query.exec();

    if (query.first() && query.value("username").isValid()) {
        QString passwd = query.value("password").toString();
        if (passwd == password) {
            qDebug()<<"login ok";
            return "loginOK";
        } else {
            qDebug()<<"wrong Password";
            return "wrongPassword";
        }
    } else {
        qDebug() << "no such user";
        return "wrongUsername";
}
}

IDatabase::IDatabase(QObject *parent) : QObject(parent)
{
    ininDatabase();
}
