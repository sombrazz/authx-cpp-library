![AuthX C++ — Cliente de licenças para Windows](docs/media/banner.svg)

**Como uma aplicação Windows confirma que uma licença ainda é válida neste computador?**

O cliente AuthX envia a chave da aplicação, a licença e o identificador do dispositivo ao [servidor AuthX](https://github.com/sombrazz/authx). A aplicação recebe um resultado booleano e pode consultar a última resposta para distinguir uma licença recusada de uma falha de comunicação.

[Fluxo de validação](#fluxo-de-validação) · [Interface pública](#interface-pública) · [Integração](#integração) · [Projeto](#estrutura-do-projeto)

## Fluxo de validação

Na primeira ativação, o servidor associa a licença ao dispositivo. Em consultas posteriores, ele verifica o vínculo, o prazo e o estado da licença. O painel administrativo fica no servidor. A aplicação Windows só precisa solicitar a validação.

![Uma solicitação de validação e duas respostas possíveis, conforme o dispositivo](docs/media/protocol.svg)

O diagrama mostra duas respostas alternativas observadas na API local. Uma licença ativa no dispositivo vinculado recebeu HTTP 200. A mesma licença apresentada por outro dispositivo recebeu HTTP 403.

## Interface pública

O arquivo [AuthXPublic.hpp](AuthX/AuthXPublic.hpp) declara a classe `AuthX::AuthXClientMaxProtection`. A aplicação pode incluir esse cabeçalho sem importar os detalhes internos da implementação.

| Método | Retorno | Finalidade |
| --- | --- | --- |
| `validateLicense(license)` | `bool` | Envia a consulta e informa se o cliente confirmou a validação. |
| `getLastResponse()` | `std::string` | Retorna a última resposta disponível para diagnóstico. |
| `getHWID()` | `std::string` | Retorna o identificador de dispositivo usado pelo cliente. |

## Integração

### 01 / Preparar o servidor

Inicie o [AuthX em ambiente local](https://github.com/sombrazz/authx#execução-local). Cadastre uma aplicação e gere uma licença de teste. A chave da aplicação identifica o produto. A licença identifica a autorização concedida ao usuário.

### 02 / Conferir o projeto Windows

O [projeto da biblioteca](AuthX/AuthX.vcxproj) define uma biblioteca estática em C++20 com o conjunto de ferramentas MSVC v143. A solução inclui configurações Win32 e x64. O transporte HTTP usa WinHTTP.

Abra [AuthX.sln](AuthX.sln) no Visual Studio com as ferramentas de desenvolvimento para desktop em C++. Confira os caminhos de inclusão, pois o projeto contém referências absolutas do ambiente original. A arquitetura escolhida para a biblioteca deve coincidir com a da aplicação.

### 03 / Consultar uma licença

Informe a **URL completa** de validação. A implementação usa o caminho recebido no construtor. Somente o endereço do servidor não identifica a rota.

```cpp
#include "AuthXPublic.hpp"

bool validarLicenca(const std::string& appKey, const std::string& licenca) {
    AuthX::AuthXClientMaxProtection cliente(
        appKey,
        "http://127.0.0.1:3000/api/v1/license/validate"
    );
    return cliente.validateLicense(licenca);
}
```

O exemplo pressupõe um servidor local na porta 3000 e uma aplicação vinculada à biblioteca. O cliente monta o corpo JSON com `app_key`, `license` e `hwid`. Use dados de teste e evite registrar chaves ou identificadores completos nos logs.

### 04 / Interpretar o resultado

| Situação | O que conferir |
| --- | --- |
| Primeira ativação | Confirme o vínculo no painel antes de repetir o teste. |
| Troca de computador | Verifique com o administrador se o vínculo anterior ainda está ativo. |
| Licença recusada | Consulte o prazo, a pausa e o bloqueio no servidor. |
| Ausência de resposta | Confira a disponibilidade do servidor, a porta e o caminho da API. |

O retorno `false` indica que o cliente não confirmou a licença. Esse valor, sozinho, não informa a causa.

## Estrutura do projeto

| Arquivo | Papel |
| --- | --- |
| [AuthX.sln](AuthX.sln) | Solução com a biblioteca e o projeto de exemplo. |
| [AuthX/AuthXPublic.hpp](AuthX/AuthXPublic.hpp) | Contrato público para aplicações consumidoras. |
| [AuthX/AuthX.cpp](AuthX/AuthX.cpp) | Implementação do cliente e comunicação HTTP. |
| [Keyauth CPP Example/main.cpp](Keyauth%20CPP%20Example/main.cpp) | Aplicação de referência incluída no repositório. |

Para emitir, prorrogar ou revogar licenças, consulte a [referência da API do servidor](https://github.com/sombrazz/authx#referência-da-api).
