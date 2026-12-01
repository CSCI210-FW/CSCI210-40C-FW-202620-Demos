#include <iostream>
#include <sqlite3.h>
#include <string>
#include <limits>
#include <iomanip>
#include "database.h"

void resetStream();
void viewAssignmentsByProject(Database &db);
void selectEmployees(sqlite3 *db);

int main()
{
    Database construct("ConstructCo.db");
    viewAssignmentsByProject(construct);
    construct.startQuery("delete from employee where emp_lname = @lname and emp_fname = @fname");
    std::string lname = "Brown";
    std::string fname = "Charlie";
    construct.bindQuery("@lname", lname);
    construct.bindQuery("@fname", "Charlie");
    construct.runQuery();
    int job = 504;
    int years = 0;
    char formatDate[80];
    time_t currentDate = time(NULL);
    strftime(formatDate, 80, "%F", localtime(&currentDate));
    std::string hireDate(formatDate);
    // hireDate += "');drop table assignment;select (select '";
    std::string query = "insert into employee(emp_lname, emp_fname,  job_code, emp_years, emp_hiredate)\n"
                        "values ('" +
                        lname + "', '" + fname + "', " + std::to_string(job) + ", " + std::to_string(years) + ",'" + hireDate + "')";
    int rc = sqlite3_exec(construct.getDB(), query.c_str(), NULL, NULL, NULL);
    if (rc != SQLITE_OK)
    {
        std::cout << "There was an error with adding charlie brown: " << sqlite3_errmsg(construct.getDB()) << std::endl;
        std::cout << query << std::endl;
    }
    selectEmployees(construct.getDB());

    return 0;
}
void resetStream()
{
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

void viewAssignmentsByProject(Database &db)
{
    std::string query = "select proj_num, proj_name from ";
    query += "project";
    sqlite3_stmt *result;
    int rc = sqlite3_prepare_v2(db.getDB(), query.c_str(), -1, &result, NULL);
    if (rc != SQLITE_OK)
    {
        sqlite3_finalize(result);
        std::cout << "There was an error with the project query: " << sqlite3_errmsg(db.getDB()) << std::endl;
        std::cout << query << std::endl;
        return;
    }
    int i = 1;
    int choice;
    std::cout << "Please choose a project: " << std::endl;
    rc = sqlite3_step(result);
    while (rc == SQLITE_ROW)
    {
        // row processing
        std::cout << i << ". " << sqlite3_column_text(result, 0); // 0 is the first column from the query
        std::cout << " - " << sqlite3_column_text(result, 1) << std::endl;
        i++;
        rc = sqlite3_step(result);
    }
    std::cin >> choice;
    while (!std::cin || choice < 1 || choice > i)
    {
        if (!std::cin) // input failure
        {
            resetStream();
        }
        std::cout << "That is not a valid choice! Try again! Please enter a number 1 - " << i - 1 << std::endl;
        std::cin >> choice;
    }
    sqlite3_reset(result);
    for (int j = 0; j < choice; j++)
    {
        sqlite3_step(result);
    }
    int proj_num = sqlite3_column_int(result, 0);
    sqlite3_finalize(result);
    query = "select assign_num as 'Assignment Num', assign_date as 'Date', "
            "proj_name as 'Project Name', emp_fname || ' ' || emp_lname as 'Employee',\n"
            "job_description as 'Job', assign_chg_hr as 'Charge/Hour', "
            "assign_hours as 'Hours', assign_charge as 'Total Charge'\n"
            "from assignment\n"
            "join employee on assignment.emp_num = employee.emp_num\n"
            "join job on assignment.assign_job = job.job_code\n"
            "join project on assignment.proj_num= project.proj_num\n"
            "where assignment.proj_num = @proj_num";
    rc = sqlite3_prepare_v2(db.getDB(), query.c_str(), -1, &result, NULL);
    if (rc != SQLITE_OK)
    {
        std::cout << "There was an error with the assignment query: " << sqlite3_errmsg(db.getDB()) << std::endl
                  << std::endl;
        std::cout << query << std::endl;
        sqlite3_finalize(result);
        return;
    }
    rc = sqlite3_bind_int(result, sqlite3_bind_parameter_index(result, "@proj_num"), proj_num);
    if (rc != SQLITE_OK)
    {
        std::cout << "There was an error with the bind assignment query: " << sqlite3_errmsg(db.getDB()) << std::endl;
        std::cout << sqlite3_expanded_sql(result) << std::endl;
        sqlite3_finalize(result);
        return;
    }
    int columnCount = sqlite3_column_count(result);
    std::cout << std::left;
    for (int i = 0; i < columnCount; i++)
    {
        std::cout << std::setw(20) << sqlite3_column_name(result, i);
    }
    std::cout << std::endl;
    for (rc = sqlite3_step(result); rc == SQLITE_ROW; rc = sqlite3_step(result))
    {
        for (int i = 0; i < columnCount; i++)
        {
            std::cout << std::setw(20) << sqlite3_column_text(result, i);
        }
        std::cout << std::endl;
    }
    /*
    while(sqlite3_step(result) == SQLITE_ROW)

    do
    {
    rc = sqlite3_step(result)
    if(rc == SQLITE_DONE)
    //row processing

    } while(rc == SQLITE_ROW)
    */

    sqlite3_finalize(result);
}

void selectEmployees(sqlite3 *db)
{
    std::string query = "select * from employee";
    sqlite3_stmt *result;
    int rc = sqlite3_prepare_v2(db, query.c_str(), -1, &result, NULL);
    int columnCount = sqlite3_column_count(result);
    for (rc = sqlite3_step(result); rc == SQLITE_ROW; rc = sqlite3_step(result))
    {
        for (int i = 0; i < columnCount; i++)
        {
            if (sqlite3_column_type(result, i) != SQLITE_NULL)
                std::cout << std::setw(20) << sqlite3_column_text(result, i);
            else
                std::cout << std::setw(20) << " ";
        }
        std::cout << std::endl;
    }
}
