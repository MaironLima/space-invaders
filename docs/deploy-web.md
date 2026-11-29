# Jogo no browser + ranking na VPS (Oracle Cloud, Arch Linux, porta 3004)

## Como funciona

```
  browser ── http://IP:3004/          → jogo (index.html + index.js + index.wasm + index.data)
          ── http://IP:3004/ranking   → página do ranking (ao vivo, via SSE)
          ── http://IP:3004/scores    → API REST (o jogo envia e lê o top 10 por aqui)
                     │
                 Node (server/server.js, porta 3004)
                     │
                 PostgreSQL (localhost:5432, fechado para fora)
```

- O jogo C++ é compilado para **WebAssembly** com o Emscripten. O SFML não roda no
  browser, então a parte gráfica, o áudio e a entrada passaram para o **raylib**,
  que compila tanto para desktop quanto para a web.
- O jogo usa a camada `gfx` (`SpaceInvaders/Gfx.h`), com a mesma forma da API do SFML
  que ele usava. Toda a lógica (inimigos, Factory, colisões, ondas, exceções) não mudou.
  Só `Gfx.cpp`, `SoundManager.cpp`, `RoundedRectShape.cpp` e a parte de janela e entrada
  de `Game.cpp` falam com o raylib.
- Um único processo Node serve tudo na porta 3004: o jogo em `/`, o ranking em
  `/ranking` e a API em `/scores`. Não é preciso Nginx.
- O jogo **não tem link** para `/ranking`, e a página do jogo também não. Só quem
  digitar a URL chega lá.
- No browser o jogo fala com a API pelo `fetch` (mesmo endereço, sem CORS), e o recorde
  e o volume ficam no IndexedDB do browser (`web/pre.js`).

Arquivos novos ou alterados para a web:

| Arquivo | O que faz |
|---|---|
| `SpaceInvaders/Gfx.h`, `Gfx.cpp` | sprites, textos, formas, triângulos, janela e teclado sobre o raylib |
| `SpaceInvaders/main.cpp` | no browser usa `emscripten_set_main_loop` (um quadro por vez) |
| `SpaceInvaders/RankingClient.cpp` | no browser usa `fetch`; no Windows continua com WinHTTP |
| `web/shell.html` | página HTML que carrega o jogo |
| `web/pre.js` | monta `/save` no IndexedDB antes do jogo começar |
| `server/server.js` | serve o jogo em `/` e o ranking em `/ranking`, porta 3004 |

## 1. Compilar o jogo para a web

O resultado (`index.html`, `.js`, `.wasm`, `.data`) é igual em qualquer máquina, então
dá para compilar no seu PC e só copiar para a VPS. Isso é o mais simples se a VPS for ARM
(Ampere, a do plano gratuito da Oracle), onde o pacote `emscripten` do Arch pode não existir.

### No Windows (emsdk)

Na primeira vez, instale o emsdk, o CMake e o Ninja:

```powershell
git clone https://github.com/emscripten-core/emsdk.git $HOME\emsdk
```

```powershell
& $HOME\emsdk\emsdk.ps1 install latest; & $HOME\emsdk\emsdk.ps1 activate latest
```

```powershell
python -m pip install --user cmake ninja
```

A cada build, na pasta do repositório:

```powershell
& $HOME\emsdk\emsdk_env.ps1
```

```powershell
emcmake cmake -S . -B build-web -G Ninja
```

```powershell
cmake --build build-web
```

Os arquivos saem em `server/public/game/`.

### Ou direto na VPS (Arch x86_64)

```bash
sudo pacman -S --needed emscripten cmake ninja git
source /etc/profile.d/emscripten.sh
emcmake cmake -S . -B build-web -G Ninja
cmake --build build-web
```

## 2. Preparar a VPS (Arch Linux)

```bash
sudo pacman -Syu --needed nodejs npm postgresql git

# PostgreSQL
sudo -iu postgres initdb -D /var/lib/postgres/data
sudo systemctl enable --now postgresql
sudo -iu postgres createuser --pwprompt invaders      # escolha uma senha
sudo -iu postgres createdb -O invaders space_invaders

# Código do servidor
git clone <url-do-repositorio> ~/space-invaders
cd ~/space-invaders/server
npm ci
cp .env.example .env
nano .env        # DATABASE_URL=postgres://invaders:SUA_SENHA@localhost:5432/space_invaders  e  PORT=3004
```

Se o jogo foi compilado no PC, copie a pasta do build (rodando no PC):

```powershell
scp server/public/game/* usuario@IP_DA_VPS:~/space-invaders/server/public/game/
```

Na VPS, crie a pasta antes: `mkdir -p ~/space-invaders/server/public/game`.

### Rodar como serviço (sobe sozinho e reinicia se cair)

`/etc/systemd/system/space-invaders.service`:

```ini
[Unit]
Description=Space Invaders (jogo + ranking)
After=network.target postgresql.service
Requires=postgresql.service

[Service]
User=SEU_USUARIO
WorkingDirectory=/home/SEU_USUARIO/space-invaders/server
ExecStart=/usr/bin/node --env-file=.env server.js
Restart=on-failure

[Install]
WantedBy=multi-user.target
```

```bash
sudo systemctl daemon-reload
sudo systemctl enable --now space-invaders
journalctl -u space-invaders -f      # deve mostrar "jogo em http://localhost:3004 ..."
```

### Ou com Docker (VPS que já tem outros projetos usando Postgres)

Use o PostgreSQL que já existe: só cria um usuário e um banco novos, sem mexer nos dos
outros projetos. O contêiner usa a rede do host, então enxerga o Postgres em `localhost:5432`
e não é preciso alterar `listen_addresses` nem `pg_hba.conf`. Ele fica limitado a 128 MB de
RAM e meia CPU; em uso normal, o Node gasta uns 40 MB.

```bash
# banco e usuário só deste projeto
sudo -iu postgres psql -c "CREATE USER invaders WITH PASSWORD 'SUA_SENHA';"
sudo -iu postgres createdb -O invaders space_invaders

cd ~/space-invaders/server
cp .env.example .env
nano .env        # DATABASE_URL=postgres://invaders:SUA_SENHA@localhost:5432/space_invaders  e  PORT=3004
docker compose up -d --build
docker compose logs -f       # deve mostrar "jogo em http://localhost:3004 ..."
```

Para atualizar depois de um `git pull`: `docker compose up -d --build`.

Se o Postgres dos outros projetos também roda em contêiner, os comandos `sudo -iu postgres`
acima viram `docker exec -it NOME_DO_CONTEINER_PG psql -U postgres ...`. O `localhost:5432`
só funciona se esse contêiner publica a porta no host (`ports: "127.0.0.1:5432:5432"`).
Se não publica, tire o `network_mode: host`, coloque o serviço na mesma rede Docker do
Postgres, use o nome do contêiner dele no `DATABASE_URL` e publique a porta com
`ports: ["3004:3004"]`.

## 3. Liberar a porta 3004

São **duas** barreiras: o firewall da Oracle (na subnet) e o firewall do próprio Linux.
As duas precisam deixar passar.

### 3a. Na Oracle Cloud (Security List da subnet)

1. No console da OCI, abra **Networking → Virtual Cloud Networks** e clique na VCN da instância.
   (Se não souber qual é: **Compute → Instances → sua instância**, e veja **Virtual cloud network** e **Subnet**.)
2. Na VCN, clique em **Subnets** e depois na subnet da instância.
3. Em **Security Lists**, clique na lista usada (normalmente **Default Security List for ...**).
4. Clique em **Add Ingress Rules** e preencha:

   | Campo | Valor |
   |---|---|
   | Stateless | desmarcado |
   | Source Type | CIDR |
   | Source CIDR | `0.0.0.0/0` (qualquer lugar) |
   | IP Protocol | TCP |
   | Source Port Range | vazio (todas) |
   | Destination Port Range | `3004` |
   | Description | Space Invaders |

5. Clique em **Add Ingress Rules**. Vale na hora.

Se a instância usa um **Network Security Group** (aparece em **Compute → Instances →
sua instância → Attached VNICs → Network security groups**), dá para colocar a mesma regra
lá em vez da Security List. Basta uma das duas permitir.

Não abra a porta 5432 (Postgres): o banco só é acessado pelo Node, na própria máquina.

### 3b. No Arch Linux (firewall do sistema)

O Arch não ativa firewall por padrão, mas imagens preparadas para a Oracle costumam vir com
regras de `iptables` que bloqueiam tudo menos o SSH. Veja o que está ativo:

```bash
sudo iptables -S INPUT
sudo nft list ruleset
systemctl is-active ufw firewalld
```

Libere a porta conforme o que estiver em uso:

```bash
# iptables (se houver uma regra REJECT/DROP no INPUT, insira antes dela; -I põe no topo)
sudo iptables -I INPUT -p tcp --dport 3004 -m conntrack --ctstate NEW -j ACCEPT
sudo sh -c 'iptables-save > /etc/iptables/iptables.rules'    # salva para o próximo boot
sudo systemctl enable iptables

# ufw
sudo ufw allow 3004/tcp

# firewalld
sudo firewall-cmd --permanent --add-port=3004/tcp && sudo firewall-cmd --reload
```

### 3c. Conferir

```bash
ss -tlnp | grep 3004                  # na VPS: o node deve estar ouvindo em *:3004
curl -I http://localhost:3004/        # na VPS: HTTP/1.1 200
```

No seu PC:

```powershell
curl.exe -I http://IP_DA_VPS:3004/
```

- **Funciona na VPS mas não no PC:** falta a regra na Oracle (3a) ou no firewall do Linux (3b).
- **Não funciona nem na VPS:** o serviço não subiu; veja `journalctl -u space-invaders`.

Depois abra `http://IP_DA_VPS:3004/` para jogar e `http://IP_DA_VPS:3004/ranking` para o ranking.

## Limites conhecidos

- **Sem HTTPS:** é HTTP puro na porta 3004. O jogo não precisa de HTTPS (não usa threads).
  Para ter HTTPS, coloque um domínio, o Nginx e o certbot na frente, nas portas 80 e 443.
- **Qualquer um pode mandar pontuação:** o `POST /scores` é público e qualquer pessoa pode
  inventar um recorde com `curl`. Isso já era assim no desktop.
- **Download de ~14 MB:** quase tudo é o `bg_music.wav`. Convertê-lo para OGG reduziria
  o arquivo para menos de 1 MB (o raylib toca OGG; é preciso trocar o nome em `Game.cpp`).
- **Tamanho fixo de 900x700:** em telas menores, uma parte do jogo fica cortada.
