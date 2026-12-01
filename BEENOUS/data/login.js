
/* ==========================================
   BEENOUS
   SISTEMA DE AUTENTICAÇÃO
   JAVASCRIPT
========================================== */


/* 1. ELEMENTOS HTML */

const themeToggle = document.getElementById("themeToggle");
const themeIcon = document.getElementById("themeIcon");

const loginForm = document.getElementById("loginForm");
const loginButton = document.getElementById("loginButton");
const loginMessage = document.getElementById("loginMessage");

const logo = document.getElementById("logo");

/* 2. CONFIGURAÇÕES */

const API_LOGIN = "/api/auth/login";
const DASHBOARD_PAGE = "/dashboard.html";


/* 3. GESTÃO DE TEMAS */

// Recuperar o tema guardado ou utilizar o escuro.

function carregarTema() {

    const temaGuardado = localStorage.getItem("beenous-theme");

    const tema = temaGuardado || "dark";

    aplicarTema(tema);

}


// Aplicar o tema escolhido.

function aplicarTema(tema) {

    const temaClaro = tema === "light";

    logo.src = temaClaro
        ? "assets/logoClaro.png"
        : "assets/logo.png";

    document.body.classList.toggle(
        "light-theme",
        temaClaro
    );

    themeIcon.textContent = temaClaro ? "☾" : "☀";

    themeToggle.setAttribute(
        "aria-label",
        temaClaro
            ? "Ativar tema escuro"
            : "Ativar tema claro"
    );

    themeToggle.setAttribute(
        "aria-pressed",
        String(temaClaro)
    );

    document
        .querySelector('meta[name="theme-color"]')
        ?.setAttribute(
            "content",
            temaClaro ? "#edf2f8" : "#06172b"
        );

    localStorage.setItem("beenous-theme", tema);

}


// Alternar entre os temas.

themeToggle.addEventListener("click", () => {

    const temaAtual = document.body.classList.contains(
        "light-theme"
    ) ? "light" : "dark";

    const novoTema = temaAtual === "dark"
        ? "light"
        : "dark";

    aplicarTema(novoTema);

});


/* 4. CARREGAR TEMA INICIAL */

carregarTema();


/* 5. MENSAGENS DO SISTEMA */

function mostrarMensagem(mensagem) {

    loginMessage.textContent = mensagem;

    loginMessage.classList.add("show");

}


function limparMensagem() {

    loginMessage.textContent = "";

    loginMessage.classList.remove("show");

}


/* 6. AUTENTICAÇÃO DO ADMINISTRADOR */

loginForm.addEventListener("submit", async (event) => {

    event.preventDefault();

    limparMensagem();

    const username = document
        .getElementById("username")
        .value
        .trim();

    const password = document
        .getElementById("password")
        .value;

    if (!username || !password) {

        mostrarMensagem(
            "Preencha todos os campos."
        );

        return;

    }

    // Desativar botão durante a autenticação.

    loginButton.disabled = true;

    loginButton.textContent = "A autenticar...";


    try {

        const resposta = await fetch(API_LOGIN, {

            method: "POST",

            headers: {
                "Content-Type": "application/json"
            },

            credentials: "same-origin",

            body: JSON.stringify({
                username: username,
                password: password
            })

        });


        const resultado = await resposta.json();


        if (!resposta.ok || resultado.success !== true) {

            throw new Error(
                resultado.message ||
                "Credenciais inválidas."
            );

        }


        // A autenticação deve ser confirmada
        // e a sessão estabelecida pelo ESP32.

        window.location.replace(DASHBOARD_PAGE);


    } catch (erro) {

        mostrarMensagem(
            erro.message ||
            "Não foi possível estabelecer ligação com o servidor."
        );

    } finally {

        loginButton.disabled = false;

        loginButton.textContent = "Entrar no sistema";

    }

});
