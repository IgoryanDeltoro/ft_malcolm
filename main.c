#include "ft_malcolm.h"

int main (int c, char **args) {

    t_ctx data;
    int sock_fd;

    ft_bzero(&data, sizeof(t_ctx));

    #ifdef BONUS
        printf("BONUS IS RUNNING\n");
        data.isBonus = 1;
        if (c == 6 && ft_strlen(args[1]) == 2 && ft_strncmp(args[1], "-v", 2) == 0) {
            data.isVarbose = 1;
            args = &args[1];
            c = 5;
        }
    #endif

    if (c != 5) {
        error_message(errno, "error: bad input arguments!", NULL);
        data.isVarbose 
        ? printf("Example:  ./ft_malcolm -v 10.12.35.255 ff:bb:ff:ff:ee:ff 10.12.10.22 10:dd:a1:ee:bb:ea\n")
        : printf("Example:  ./ft_malcolm 10.12.35.255 ff:bb:ff:ff:ee:ff 10.12.10.22 10:dd:a1:ee:bb:ea\n");
        return 1;
    }

    if (getuid() != 0) {
        error_message(errno, "error: must be run as root (try sudo)", NULL);
        return 1;
    }

    setup_signal();

    if (parse_arguments(&data, args) == -1) 
        return 1;

    if (get_interface(&data) == -1)
        return 1;

    sock_fd = create_arp_socket();
    if (sock_fd == -1) return 1;

    if (wait_for_arp_request(sock_fd, &data) == -1) {
        close(sock_fd);
        return 1;
    }
    
    if (send_arp_reply(sock_fd, &data) == -1) {
        close(sock_fd);
        return 1;
    }

    close(sock_fd);
    printf("Exiting program...\n");
    return 0;
}