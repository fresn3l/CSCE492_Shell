# CSCE 492 - Remote Shell

A TCP-based remote shell system consisting of a server and client. The client connects to the server and sends shell commands; the server executes them and returns the output.

## Team Members

- [Your Name 1]
- [Your Name 2]
- [Your Name 3] (if applicable)

## Collaborators / Discussion

List anyone (outside your team) you discussed this assignment with, or write "None."

## Requirements

- C compiler (gcc)
- POSIX-compliant system (Linux, macOS)

## Compilation

To build both the server and client:

```bash
make
```

To build individually:

```bash
make server   # Build server only
make client   # Build client only
```

To remove compiled executables:

```bash
make clean
```

## Usage

### Server

Run the server on the **remote machine**:

```bash
./server [port]
```

- `port` is optional; defaults to 8080 if not specified.
- The server will bind to all interfaces and wait for connections.
- Example: `./server 8080` or `./server`

### Client

Run the client on the **local machine**:

```bash
./client <host> [port]
```

- `host` - Hostname or IP address of the server
- `port` - Optional; defaults to 8080 if not specified.
- Example: `./client 192.168.1.100 8080` or `./client myserver.example.com`

Once connected:
- Enter shell commands at the `>` prompt.
- Output from the server is displayed on stdout.
- Type `quit` to disconnect and exit the client.

## Example Session

**On server machine (e.g., 192.168.1.100):**
```bash
$ ./server 8080
Server listening on port 8080...
Client (192.168.1.50: 54321) Connected to the server successfully
```

**On client machine:**
```bash
$ ./client 192.168.1.100 8080
Connected to the server (192.168.1.100: 8080) successfully
> ls -la
total 24
drwxr-xr-x  4 user  staff   128 Feb 13 10:00 .
drwxr-xr-x  ...
> ps -ael
  UID   PID  ...
> quit
Disconnected from server.
```

## Architecture

- **Server**: Accepts TCP connections, forks a child process for each client. The child receives commands, parses them into arguments, forks again to run `execvp()`, redirects stdout/stderr to the socket, and returns output to the client.
- **Client**: Connects to the server, sends user commands, and displays received output until the user enters `quit`.

## Notes

- Commands are assumed not to require stdin.
- The server supports multiple simultaneous clients via forked children.
- Use `make` to compile; see above for build options.
