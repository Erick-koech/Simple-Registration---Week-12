// registration.cpp
#include <iostream>
#include <string>
#include <vector>
#include <memory>
#include <algorithm>

class Course; // forward

class Student {
public:
    int id;
    std::string name;
    Student(int i, std::string n) : id(i), name(std::move(n)) {}

    void enroll(const std::shared_ptr<Course>& course);
    void withdraw(int courseCode);
    void listCourses() const;

private:
    std::vector<std::weak_ptr<Course>> courses; // association to Course
    friend class Course;
};

class Course {
public:
    int code;
    std::string title;
    Course(int c, std::string t) : code(c), title(std::move(t)) {}

    void addStudent(const std::shared_ptr<Student>& student);
    void removeStudent(int studentId);
    void listStudents() const;

private:
    std::vector<std::weak_ptr<Student>> students; // association to Student
    friend class Student;
};

void Student::enroll(const std::shared_ptr<Course>& course) {
    // avoid duplicates
    for (auto &w : courses) if (auto s = w.lock()) if (s->code == course->code) return;
    courses.push_back(course);
}

void Student::withdraw(int courseCode) {
    courses.erase(std::remove_if(courses.begin(), courses.end(),
        [&](const std::weak_ptr<Course>& w) {
            if (auto p = w.lock()) return p->code == courseCode;
            return true;
        }), courses.end());
}

void Student::listCourses() const {
    std::cout << "Student " << id << " - " << name << " is enrolled in:\n";
    for (auto &w : courses) if (auto c = w.lock())
        std::cout << "  " << c->code << " - " << c->title << '\n';
}

void Course::addStudent(const std::shared_ptr<Student>& student) {
    for (auto &w : students) if (auto s = w.lock()) if (s->id == student->id) return;
    students.push_back(student);
}

void Course::removeStudent(int studentId) {
    students.erase(std::remove_if(students.begin(), students.end(),
        [&](const std::weak_ptr<Student>& w) {
            if (auto p = w.lock()) return p->id == studentId;
            return true;
        }), students.end());
}

void Course::listStudents() const {
    std::cout << "Course " << code << " - " << title << " has students:\n";
    for (auto &w : students) if (auto s = w.lock())
        std::cout << "  " << s->id << " - " << s->name << '\n';
}

// Registrar depends on Student and Course to perform registration operations.
class Registrar {
public:
    std::shared_ptr<Student> createStudent(int id, const std::string& name) {
        auto s = std::make_shared<Student>(id, name);
        students.push_back(s);
        return s;
    }

    std::shared_ptr<Course> createCourse(int code, const std::string& title) {
        auto c = std::make_shared<Course>(code, title);
        courses.push_back(c);
        return c;
    }

    bool registerStudentToCourse(int studentId, int courseCode) {
        auto s = findStudent(studentId);
        auto c = findCourse(courseCode);
        if (!s || !c) return false;
        s->enroll(c);
        c->addStudent(s);
        return true;
    }

    bool unregisterStudentFromCourse(int studentId, int courseCode) {
        auto s = findStudent(studentId);
        auto c = findCourse(courseCode);
        if (!s || !c) return false;
        s->withdraw(courseCode);
        c->removeStudent(studentId);
        return true;
    }

    void listAll() const {
        for (auto& s : students) s->listCourses();
        for (auto& c : courses) c->listStudents();
    }

private:
    std::shared_ptr<Student> findStudent(int id) const {
        for (auto& s : students) if (s->id == id) return s;
        return nullptr;
    }
    std::shared_ptr<Course> findCourse(int code) const {
        for (auto& c : courses) if (c->code == code) return c;
        return nullptr;
    }

    std::vector<std::shared_ptr<Student>> students;
    std::vector<std::shared_ptr<Course>> courses;
};

int main() {
    Registrar reg;
    reg.createStudent(1, "Alice");
    reg.createStudent(2, "Bob");
    reg.createCourse(101, "Intro to C++");
    reg.createCourse(202, "Data Structures");

    reg.registerStudentToCourse(1, 101);
    reg.registerStudentToCourse(1, 202);
    reg.registerStudentToCourse(2, 101);

    reg.listAll();

    reg.unregisterStudentFromCourse(1, 101);
    std::cout << "\nAfter unenrollment:\n";
    reg.listAll();

    return 0;
}