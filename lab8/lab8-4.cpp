#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <unordered_map>
#include <memory>
#include <utility>
#include <algorithm>

/**
 * Приоритет задачи.
 */
enum class Priority { LOW, MEDIUM, HIGH };

std::string priorityName(Priority priority){
    std::string name = "";
    switch (priority) {
        case Priority::LOW:
            name = "низкий";
            break;
        case Priority::MEDIUM:
            name = "средний";
            break;
        case Priority::HIGH:
            name = "высокий";
            break;
    }
    return name;
}

/**
 * Интерфейс задачи.
 */
class ITask {
public:
    virtual ~ITask(){
    }

    virtual int getId() const = 0;
    virtual const std::string& getTitle() const = 0;
    virtual Priority getPriority() const = 0;
    virtual int getAssigneeId() const = 0;
    virtual void setAssigneeId(int assignee_id) = 0;
};

/**
 * Интерфейс репозитория задач.
 */
class ITaskRepository {
public:
    virtual ~ITaskRepository(){
    }

    virtual bool add(std::unique_ptr<ITask> p_task) = 0;
    virtual bool remove(int task_id) = 0;
    virtual ITask* findById(int task_id) const = 0;
    virtual std::vector<ITask*> getByAssignee(int assignee_id) const = 0;
    virtual bool reassign(int task_id, int new_assignee_id) = 0;
    virtual const std::vector<std::unique_ptr<ITask>>& getAll() const = 0;
};

/**
 * Задача: хранит данные.
 */
class Task : public ITask {
private:
    int _id;
    std::string _title;
    Priority _priority;
    int _assignee_id;

public:
    Task(int id, const std::string& title, Priority priority, int assignee_id)
        : _id(id), _title(title), _priority(priority), _assignee_id(assignee_id){
    }

    int getId() const override {
        return _id;
    }

    const std::string& getTitle() const override {
        return _title;
    }

    Priority getPriority() const override {
        return _priority;
    }

    int getAssigneeId() const override {
        return _assignee_id;
    }

    void setAssigneeId(int assignee_id) override {
        _assignee_id = assignee_id;
    }
};

/**
 * Репозиторий задач.
 * _tasks — последовательный контейнер (владеет задачами),
 * _index — ассоциативный контейнер для быстрого поиска по id.
 */
class TaskRepo : public ITaskRepository {
private:
    std::vector<std::unique_ptr<ITask>> _tasks;
    std::unordered_map<int, ITask*> _index;

public:
    bool add(std::unique_ptr<ITask> p_task) override {
        if (p_task == nullptr || _index.count(p_task->getId()) > 0) {
            return false;
        }
        _index[p_task->getId()] = p_task.get();
        _tasks.push_back(std::move(p_task));
        return true;
    }

    bool remove(int task_id) override {
        if (_index.erase(task_id) == 0) {
            return false;
        }
        auto it = std::find_if(_tasks.begin(), _tasks.end(), [task_id](const std::unique_ptr<ITask>& p_task){
            return p_task->getId() == task_id;
        });
        _tasks.erase(it);
        return true;
    }

    ITask* findById(int task_id) const override {
        ITask* p_found = nullptr;
        auto it = _index.find(task_id);
        if (it != _index.end()) {
            p_found = it->second;
        }
        return p_found;
    }

    /**
     * Полный перебор с фильтрацией по исполнителю.
     */
    std::vector<ITask*> getByAssignee(int assignee_id) const override {
        std::vector<ITask*> result;
        for (const std::unique_ptr<ITask>& p_task : _tasks) {
            if (p_task->getAssigneeId() == assignee_id) {
                result.push_back(p_task.get());
            }
        }
        return result;
    }

    /**
     * Переназначение: обновляет исполнителя у найденного объекта задачи.
     */
    bool reassign(int task_id, int new_assignee_id) override {
        ITask* p_task = findById(task_id);
        if (p_task == nullptr) {
            return false;
        }
        p_task->setAssigneeId(new_assignee_id);
        return true;
    }

    const std::vector<std::unique_ptr<ITask>>& getAll() const override {
        return _tasks;
    }
};

/**
 * Пользователь (исполнитель).
 */
struct User {
    int id = 0;
    std::string name = "";
};

/**
 * Репозиторий пользователей.
 */
class UserRepo {
private:
    std::map<int, User> _users;

public:
    bool add(const User& user){
        bool is_inserted = _users.insert({user.id, user}).second;
        return is_inserted;
    }

    bool exists(int user_id) const {
        return _users.count(user_id) > 0;
    }

    std::string nameOf(int user_id) const {
        std::string name = "<нет>";
        auto it = _users.find(user_id);
        if (it != _users.end()) {
            name = it->second.name;
        }
        return name;
    }
};

/**
 * Проект: агрегирует репозиторий задач и репозиторий пользователей
 * (хранит ссылки, но не владеет ими) и ведёт категории.
 */
class Project {
private:
    ITaskRepository& _tasks;
    UserRepo& _users;
    std::map<std::string, std::vector<int>> _categories;

public:
    Project(ITaskRepository& tasks, UserRepo& users) : _tasks(tasks), _users(users){
    }

    void addToCategory(const std::string& category, int task_id){
        _categories[category].push_back(task_id);
    }

    /**
     * Массовое переназначение всех задач категории.
     * Задачи передаются последовательно; если какая-то не найдена,
     * все уже сделанные изменения откатываются.
     */
    bool reassignCategory(const std::string& category, int new_assignee_id){
        auto category_it = _categories.find(category);
        if (category_it == _categories.end()) {
            std::cout << "  Ошибка: категория \"" << category << "\" не существует" << std::endl;
            return false;
        }
        if (!_users.exists(new_assignee_id)) {
            std::cout << "  Ошибка: пользователь " << new_assignee_id << " не найден" << std::endl;
            return false;
        }

        std::vector<std::pair<int, int>> backup;
        for (int task_id : category_it->second) {
            ITask* p_task = _tasks.findById(task_id);
            if (p_task == nullptr) {
                std::cout << "  Ошибка: задача " << task_id << " не найдена, откат " << backup.size()
                          << " изменений" << std::endl;
                for (auto it = backup.rbegin(); it != backup.rend(); ++it) {
                    _tasks.reassign(it->first, it->second);
                }
                return false;
            }
            backup.push_back({task_id, p_task->getAssigneeId()});
            _tasks.reassign(task_id, new_assignee_id);
            std::cout << "  Задача " << task_id << " -> " << _users.nameOf(new_assignee_id) << std::endl;
        }
        return true;
    }

    void printTask(const ITask& task) const {
        std::cout << "  #" << task.getId() << " \"" << task.getTitle() << "\", приоритет "
                  << priorityName(task.getPriority()) << ", исполнитель " << _users.nameOf(task.getAssigneeId())
                  << std::endl;
    }

    void printAll() const {
        for (const std::unique_ptr<ITask>& p_task : _tasks.getAll()) {
            printTask(*p_task);
        }
    }

    void printByAssignee(int assignee_id) const {
        std::cout << "Задачи пользователя " << _users.nameOf(assignee_id) << ":" << std::endl;
        std::vector<ITask*> tasks = _tasks.getByAssignee(assignee_id);
        if (tasks.empty()) {
            std::cout << "  нет" << std::endl;
        }
        for (ITask* p_task : tasks) {
            printTask(*p_task);
        }
    }

    void printCategories() const {
        for (const auto& [category, task_ids] : _categories) {
            std::cout << "  " << category << ":";
            for (int task_id : task_ids) {
                std::cout << " " << task_id;
            }
            std::cout << std::endl;
        }
    }
};

int main(){
    const int ALICE_ID = 1;
    const int BOB_ID = 2;
    const int CAROL_ID = 3;
    const int UNKNOWN_USER_ID = 42;
    const int MISSING_TASK_ID = 999;

    UserRepo users;
    users.add({ALICE_ID, "Алиса"});
    users.add({BOB_ID, "Боб"});
    users.add({CAROL_ID, "Кэрол"});

    TaskRepo tasks;
    tasks.add(std::make_unique<Task>(101, "Схема БД", Priority::HIGH, ALICE_ID));
    tasks.add(std::make_unique<Task>(102, "REST API", Priority::HIGH, ALICE_ID));
    tasks.add(std::make_unique<Task>(103, "Авторизация", Priority::MEDIUM, BOB_ID));
    tasks.add(std::make_unique<Task>(104, "Главная страница", Priority::MEDIUM, BOB_ID));
    tasks.add(std::make_unique<Task>(105, "Стили кнопок", Priority::LOW, ALICE_ID));
    tasks.add(std::make_unique<Task>(106, "Черновик", Priority::LOW, CAROL_ID));
    bool is_duplicate_added = tasks.add(std::make_unique<Task>(101, "Дубликат", Priority::LOW, BOB_ID));

    Project project(tasks, users);

    std::cout << "===== Базовый этап =====" << std::endl;
    std::cout << "Все задачи:" << std::endl;
    project.printAll();
    std::cout << "Добавление задачи с повторным id 101: " << (is_duplicate_added ? "успех" : "отказ") << std::endl;

    std::cout << std::endl;
    project.printByAssignee(ALICE_ID);

    std::cout << std::endl << "Поиск по id 103:" << std::endl;
    ITask* p_found = tasks.findById(103);
    if (p_found != nullptr) {
        project.printTask(*p_found);
    }

    std::cout << std::endl << "Переназначение задачи 105 на Боба: "
              << (tasks.reassign(105, BOB_ID) ? "успех" : "ошибка") << std::endl;
    project.printByAssignee(BOB_ID);

    std::cout << std::endl << "Удаление задачи 106: " << (tasks.remove(106) ? "успех" : "ошибка") << std::endl;
    std::cout << "Повторное удаление 106: " << (tasks.remove(106) ? "успех" : "ошибка") << std::endl;
    project.printByAssignee(CAROL_ID);

    std::cout << std::endl << "===== Усложнённый этап: категории =====" << std::endl;
    project.addToCategory("backend", 101);
    project.addToCategory("backend", 102);
    project.addToCategory("backend", 103);
    project.addToCategory("frontend", 104);
    project.addToCategory("frontend", 105);
    project.addToCategory("frontend", MISSING_TASK_ID);
    std::cout << "Категории:" << std::endl;
    project.printCategories();

    std::cout << std::endl << "Массовое переназначение backend -> Кэрол:" << std::endl;
    bool is_backend_ok = project.reassignCategory("backend", CAROL_ID);
    std::cout << "Результат: " << (is_backend_ok ? "успех" : "откат") << std::endl;

    std::cout << std::endl << "Массовое переназначение frontend -> Алиса (есть несуществующая задача 999):"
              << std::endl;
    bool is_frontend_ok = project.reassignCategory("frontend", ALICE_ID);
    std::cout << "Результат: " << (is_frontend_ok ? "успех" : "откат") << std::endl;

    std::cout << std::endl << "Переназначение на несуществующего пользователя:" << std::endl;
    bool is_unknown_ok = project.reassignCategory("backend", UNKNOWN_USER_ID);
    std::cout << "Результат: " << (is_unknown_ok ? "успех" : "отказ") << std::endl;

    std::cout << std::endl << "Итоговое состояние:" << std::endl;
    project.printAll();
    return 0;
}
