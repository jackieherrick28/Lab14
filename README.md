# Lab 14 — Networking Banking Application

Authors: Jackie Herrick and Ava Latoria

## Build

```sh
make
```

## Run

Start the server in one terminal, then start the client in another:

```sh
./Server
./Client
```

The client accepts commands in this format:

```text
<account number> deposit <amount>
<account number> withdraw <amount>
<account number> balance
exit
```

The server uses TCP on port 1234 and writes each banking transaction to
`transactions.log`. Entering `exit` (in any letter case) closes the client
connection cleanly.
