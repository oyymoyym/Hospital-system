#ifndef IDATABASE_H
#define IDATABASE_H

#include <QObject>
#include <QList>
#include <QPair>
#include <QString>
#include <QtSql>
#include <QSqlDatabase>
#include <QDataWidgetMapper>

#define DOCTOR_DEPT_COLUMN 3
class IDatabase : public QObject
{
    Q_OBJECT
public:

    static IDatabase &getInstance()
    {
        static IDatabase instance;
        return instance;
    }

    QString userLogin(QString useName,QString pasword);

private:
    explicit IDatabase(QObject *parent = nullptr);

    IDatabase(IDatabase const &)=delete;
    void operator=(IDatabase const &)=delete;

    QSqlDatabase database;

    void ininDatabase();

    QString nextDepartmentId();

    void refreshDoctorRelation();

signals:


public:
    bool initPatientModel();
    int addNewPatient();
    QSqlTableModel *patientTabModel;
    QItemSelectionModel *thePatientSelection;
    bool searchPatient(QString filter);
    bool deleteCurrentPatient();
    bool submitPatientEdit();
    void revertPatientEdit();

    bool initDoctorModel();
    int addNewDoctor();
    QSqlRelationalTableModel *doctorTabModel = nullptr;
    QItemSelectionModel *theDoctorSelection = nullptr;
    bool searchDoctor(QString filter);
    bool deleteCurrentDoctor();
    bool submitDoctorEdit();
    void revertDoctorEdit();
    // 供编辑页填充“科室”下拉框：first = Department.ID，second = Department.NAME
    QList<QPair<QString, QString> > allDepartments();

    // ===== 科室管理 =====
    bool initDepartmentModel();
    int addNewDepartment();
    QSqlTableModel *departmentTabModel = nullptr;
    QItemSelectionModel *theDepartmentSelection = nullptr;
    bool searchDepartment(QString filter);
    bool deleteCurrentDepartment();
    bool submitDepartmentEdit();
    void revertDepartmentEdit();
    // 删除科室前的引用检查：该科室下还有多少位医生
    int doctorCountInDepartment(const QString &deptId);
    // 科室重名校验，exceptId 用于“修改”时排除自己
    bool departmentNameExists(const QString &name, const QString &exceptId = QString());

};

#endif // IDATABASE_H
