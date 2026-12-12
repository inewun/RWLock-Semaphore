Братчичков Геннадий ИТ-13,14-2024

## Задание
Напишите код RWLock со справедливым распределением (без голодания потоков).


Используйте описание из: [Readers–writers problem](https://en.wikipedia.org/wiki/Readers%E2%80%93writers_problem)

Интерфейс:
```c++
class RWLock {
  // Exclusive (writers)
  void AcquireExclusive();
  void ReleaseExclusive();

  // Shared (readers)
  void AcquireShared();
  void ReleaseShared();
}
```

#### Продвинутое задание
Доработайте класс настройкой режима работы:
* Приоритет писателей
* Приоритет читателей
* Справедливое распределение
