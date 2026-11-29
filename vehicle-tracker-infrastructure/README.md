# Infrastructure Docs

Documentation for `vehicle-tracker-infrastructure`, the part of the project that deploys the vehicle tracker services to the VPS.

The services run on k3s and are deployed with Ansible from GitHub Actions ([#283](https://github.com/diogocerqueiralima/vehicle-tracker/issues/283)). The VPS runs in a homelab, so the workflow reaches it through a WireGuard tunnel and then connects over SSH.

## Users

- `playbooks/site.yml` provisions the host. A maintainer runs it by hand from their PC, as `root`. Root's SSH key is never stored in GitHub.
- `playbooks/deploy.yml` runs from GitHub Actions as `deploy`, an unprivileged user. Its private key is the `VPS_SSH_KEY` secret, so a leak from CI does not give root access.

## Contents

- [Certificates](docs/certificates.md): the TLS certificates on the VPS, how Ansible sets their permissions and how the containers use them.
- [TPM](docs/tpm.md): what a TPM is, why the Identity Service CA key lives in one and how the `tpm` Ansible role sets it up.

## Running the playbooks

The playbooks need `ansible-core` and the collections listed in `ansible/requirements.yml`. Run the commands from the `ansible/` directory, because that is where `ansible.cfg` is read.

```bash
cd ansible
ansible-galaxy collection install -r requirements.yml
```

## k3s

The `k3s` role, part of `site.yml`, installs the version in `k3s_version` as a single server node:

- **Harbor:** `/etc/rancher/k3s/registries.yaml` points to the homelab CA. The login, from `HARBOR_USERNAME` and `HARBOR_PASSWORD`, goes in the `harbor-pull` Secret of the `vehicle-tracker` namespace, which the Deployments of the app use in `imagePullSecrets`. Use a Harbor robot account that can only **pull** from the `vehicle-tracker` project, because the `deploy` account and Headlamp can read the Secret. Single-quote its name, which holds a `$`. After changing the credentials, run `site.yml` again.
- **Secrets:** encryption at rest is enabled. The key is on the same host.
- **Firewall:** `ufw` stays on and allows the pod and service networks. The Kubernetes API (6443) is not opened.
- **Access:** only `root` can read the administrator kubeconfig. The role creates the `vehicle-tracker` namespace and gives the `deploy` user its own kubeconfig (`/home/deploy/.kube/config`), which only works in that namespace. It cannot delete resources through the API, but it can still change or destroy the data inside the volumes (by running a new pod on them) and stop the app, so keep backups where it cannot change them. The namespace rejects privileged pods and mounts of host directories. The token does not expire. A person with this kubeconfig can read the Secrets of the namespace, so treat it as full control of the app.
- **nginx:** the bundled Traefik is disabled, because nginx handles the incoming traffic. ServiceLB stays enabled to publish the nginx ports. `ufw` may not block the ports that Kubernetes publishes, so check from outside what is reachable.

Run it on a test VM before the VPS ([#283](https://github.com/diogocerqueiralima/vehicle-tracker/issues/283)).

## Headlamp

[Headlamp](https://headlamp.dev) is a web UI for the cluster. The `headlamp` role, part of `site.yml`, installs it in its own namespace and publishes it on port 4466, only for the VPN subnet (`vpn_cidr`), which the role also allows in `ufw`.

1. Connect to the VPN.
2. Create a token to sign in with, which expires after 8 hours:

   ```bash
   ssh root@10.10.10.40 kubectl create token headlamp-admin -n headlamp --duration=8h
   ```

3. Open <http://10.10.10.40:4466> and paste the token.

The `headlamp-admin` account is a **cluster administrator**: it can read every Secret, change or delete any resource and, through a privileged pod, control the host. Treat its token like root access to the VPS: create short-lived tokens and do not share them.

The connection is plain HTTP. The VPN encrypts it only up to where the VPN ends: past that point, the admin token and the Secrets cross the network unencrypted.

## Deploy

`playbooks/deploy.yml` runs the `app` role, which applies the manifests in `ansible/roles/app/templates/` with `kubectl apply`, waits for every Deployment to be ready and, if `kafka_topics` is not empty, runs a Job that creates the missing Kafka topics. The Job is removed an hour after it finishes. It deploys `postgres` (TimescaleDB), `kafka`, `mosquitto`, `nginx` and the services in `app_services`.

- Only nginx is reachable from outside, on port 8883 (MQTT).
- The configuration files in `ansible/roles/app/files/` become ConfigMaps. Changing one restarts the pods that use it.
- The TLS files in `/etc/tracker/certs` are copied into the `mqtt-tls` Secret. After replacing them, run `site.yml` and then deploy.
- Data is kept in the `postgres-data`, `kafka-data` and `mosquitto-data` volumes, under `/var/lib/rancher/k3s/storage`. It is not backed up, and data from the Podman volumes is not moved over.
- The PostgreSQL user and password only apply when its volume is first initialized. Changing the secrets later does not change them in the database. No database or schema is created for the services yet.
- A deploy does not remove resources that were taken out of the manifests. Remove them by hand, as `root`.
- No resource requests or limits are set yet.

Run `site.yml` before the first deploy.

## Deploy secrets

The deploy reads these from the environment. The **Deploy Infrastructure** workflow takes them from GitHub Secrets, together with `WG_CONFIG_FILE` and `VPS_SSH_KEY`.

| Variable | Used by |
|---|---|
| `HARBOR_URL` | The image names, e.g. `registry.homelab` |
| `POSTGRES_USER`, `POSTGRES_PASSWORD` | `postgres` |
| `KEYCLOAK_ISSUER_URI` | `api-gateway`: the Keycloak realm URL, which must match the `iss` claim of the tokens and be reachable from the container |

## Image tags

The application services are listed in `app_services`, in `ansible/inventory/production/group_vars/all.yml`. Their images are `registry.homelab/vehicle-tracker/<service>:<tag>`, and each tag is a variable in the same file, such as `api_gateway_tag`.

To upgrade or roll back a service, change its tag and merge the change to `main`. The **Deploy Infrastructure** workflow then deploys it.

After the images are pushed, the **Backend Build & Push** workflow runs `.github/scripts/update-image-tags.sh`. It opens one pull request, on the `chore/update-image-tags` branch, with the new tag of each service that changed. Merging it deploys those versions. A newer build updates the same pull request.

A service changed if a file copied into its image is different from the version of the tag on `main`. The script reads those files from the `COPY` lines of the service's `Containerfile`. For other changes, such as a new base image or a change to the build script, update the tag by hand.

To add a service, add it to `app_services` with a `<service>_tag` variable, for example `asset_service_tag` for `asset-service`. The value must be a quoted tag of an image that exists in Harbor. The script and the workflow do not need changes. Every top-level variable ending in `_tag` is treated as a service tag, so do not use that suffix for anything else.

The workflow opens the pull request with the built-in `GITHUB_TOKEN`, so:

- In **Settings → Actions → General → Workflow permissions**, enable **Allow GitHub Actions to create and approve pull requests**.
- On the tag pull request, select **Approve workflows to run** in the merge box. The required checks do not run until then.
