//UA

# ArtGallery

Вебдодаток для публікації, перегляду та збереження цифрових артів. Бекенд написано на C++ з мікрофреймворком [Crow](https://crowcpp.org), фронтенд — на чистому HTML/CSS/JavaScript. Дані зберігаються у бінарних файлах `.dat` без використання сторонніх СКБД.

## Можливості

- Реєстрація та авторизація користувачів (хешування паролів)
- Публікація артів: назва, опис, категорія, теги, зображення (drag-and-drop)
- Режим чернетки — арт видимий лише автору
- Лайки та коментарі
- Пошук за назвою, фільтрація за категоріями та тегами
- Персональні колекції (приватні та публічні)
- Профіль користувача з аватаркою та біографією
- Адмін-панель: керування користувачами (блокування/видалення) та модерація артів

## Технології

**Бекенд:** C++17, Crow, Asio
**Фронтенд:** HTML5, CSS3, Vanilla JavaScript (Fetch API)
**Зберігання даних:** бінарні файли `.dat`

## Структура проєкту

```
ArtGallery/
├── src/
│   ├── main.cpp              # точка входу, всі маршрути
│   ├── ArtworkService.cpp    # арти, лайки, коментарі, колекції
│   ├── UserService.cpp       # користувачі
│   └── TagService.cpp        # теги
├── include/
│   ├── crow_all.h
│   └── asio/
├── frontend/                 # HTML-сторінки
├── css/
│   └── style.css
├── js/
│   └── app.js
├── ArtworkService.h
├── UserService.h
└── TagService.h
```

Директорії `data/` та `uploads/` створюються автоматично при першому запуску.

## Встановлення та запуск

### Вимоги

- Компілятор GCC (MinGW-w64) з підтримкою C++17

### Компіляція

```bash
g++ src/main.cpp src/ArtworkService.cpp src/UserService.cpp src/TagService.cpp -Iinclude -std=c++17 -o server.exe -lws2_32 -lmswsock
```

### Запуск

```bash
./server.exe
```

Сервер стартує на порту `8080`. Відкрийте у браузері:

```
http://localhost:8080
```

### Адміністратор

Зареєструйтесь з електронною поштою `admin@gmail.com` — система автоматично присвоїть роль `admin`.

## API

| Метод | Маршрут | Опис |
|---|---|---|
| POST | `/api/register` | Реєстрація |
| POST | `/api/login` | Вхід |
| POST | `/api/logout` | Вихід |
| GET | `/api/me` | Дані поточного користувача |
| GET | `/api/artworks` | Список артів (`q`, `tag`, `category`, `drafts`) |
| GET | `/api/artworks/:id` | Арт за ID |
| GET | `/api/artworks/user/:id` | Арти користувача |
| POST | `/api/artworks` | Створити арт |
| PUT | `/api/artworks/:id` | Редагувати арт |
| DELETE | `/api/artworks/:id` | Видалити арт |
| POST | `/api/likes/:artId` | Лайк/анлайк |
| GET | `/api/comments/:artId` | Коментарі арту |
| POST | `/api/comments/:artId` | Додати коментар |
| DELETE | `/api/comments/:id` | Видалити коментар |
| GET | `/api/collections/:userId` | Колекції користувача |
| POST | `/api/collections` | Створити колекцію |
| DELETE | `/api/collections/:id` | Видалити колекцію |
| GET | `/api/tags` | Список тегів |
| GET | `/api/admin/users` | Список користувачів (admin) |
| POST | `/api/admin/block/:id` | Блокувати користувача (admin) |
| DELETE | `/api/admin/users/:id` | Видалити користувача (admin) |

## Автор

Челова Діна — Чернівецький політехнічний фаховий коледж, спеціальність 121 «Інженерія програмного забезпечення»

//ENG

# ArtGallery

A web application for publishing, browsing, and saving digital artworks. The backend is written in C++ using the [Crow](https://crowcpp.org) microframework, the frontend is built with plain HTML/CSS/JavaScript. All data is stored in binary `.dat` files with no external database required.

## Features

- User registration and login (password hashing)
- Artwork publishing: title, description, category, tags, image (drag-and-drop)
- Draft mode — artwork visible only to the author
- Likes and comments
- Search by title, filtering by category and tags
- Personal collections (private and public)
- User profile with avatar and bio
- Admin panel: user management (block/delete) and content moderation

## Tech Stack

**Backend:** C++17, Crow, Asio  
**Frontend:** HTML5, CSS3, Vanilla JavaScript (Fetch API)  
**Storage:** binary `.dat` files

## Project Structure

```
ArtGallery/
├── src/
│   ├── main.cpp              # entry point, all routes
│   ├── ArtworkService.cpp    # artworks, likes, comments, collections
│   ├── UserService.cpp       # users
│   └── TagService.cpp        # tags
├── include/
│   ├── crow_all.h
│   └── asio/
├── frontend/                 # HTML pages
├── css/
│   └── style.css
├── js/
│   └── app.js
├── ArtworkService.h
├── UserService.h
└── TagService.h
```

The `data/` and `uploads/` directories are created automatically on first run.

## Installation & Setup

### Requirements

- GCC compiler (MinGW-w64) with C++17 support

### Build

```bash
g++ src/main.cpp src/ArtworkService.cpp src/UserService.cpp src/TagService.cpp -Iinclude -std=c++17 -o server.exe -lws2_32 -lmswsock
```

### Run

```bash
./server.exe
```

The server starts on port `8080`. Open in your browser:

```
http://localhost:8080
```

### Admin account

Register with the email `admin@gmail.com` — the system will automatically assign the `admin` role.

## API Reference

| Method | Route | Description |
|---|---|---|
| POST | `/api/register` | Register |
| POST | `/api/login` | Login |
| POST | `/api/logout` | Logout |
| GET | `/api/me` | Current user data |
| GET | `/api/artworks` | Artwork list (`q`, `tag`, `category`, `drafts`) |
| GET | `/api/artworks/:id` | Artwork by ID |
| GET | `/api/artworks/user/:id` | Artworks by user |
| POST | `/api/artworks` | Create artwork |
| PUT | `/api/artworks/:id` | Update artwork |
| DELETE | `/api/artworks/:id` | Delete artwork |
| POST | `/api/likes/:artId` | Like / unlike |
| GET | `/api/comments/:artId` | Artwork comments |
| POST | `/api/comments/:artId` | Add comment |
| DELETE | `/api/comments/:id` | Delete comment |
| GET | `/api/collections/:userId` | User collections |
| POST | `/api/collections` | Create collection |
| DELETE | `/api/collections/:id` | Delete collection |
| GET | `/api/tags` | Tag list |
| GET | `/api/admin/users` | All users (admin) |
| POST | `/api/admin/block/:id` | Block user (admin) |
| DELETE | `/api/admin/users/:id` | Delete user (admin) |

## Author

Chelova Dina — Chernivtsi Polytechnic College, specialty 121 Software Engineering
